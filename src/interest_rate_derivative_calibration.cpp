#include "quant/interest_rate_derivative_calibration.hpp"

#include "quant/coupon_bond_options.hpp"
#include "interest_rate_calibration_common.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace quant {
namespace {

using calibration_detail::Point;

struct ParameterBounds
{
    Point lower;
    Point upper;
};

void validate_quotes(
    const std::vector<SwaptionMarketQuote>& quotes)
{
    if (quotes.size() < 3)
    {
        throw std::invalid_argument(
            "At least three swaption quotes are required.");
    }

    for (const auto& quote : quotes)
    {
        if (!std::isfinite(quote.expiry) || quote.expiry < 0.0)
        {
            throw std::invalid_argument(
                "Swaption expiries must be finite and non-negative.");
        }

        if (!std::isfinite(quote.fixed_rate) ||
            quote.fixed_rate <= 0.0)
        {
            throw std::invalid_argument(
                "Swaption fixed rates must be finite and positive.");
        }

        if (!std::isfinite(quote.notional) ||
            quote.notional <= 0.0)
        {
            throw std::invalid_argument(
                "Swaption notionals must be finite and positive.");
        }

        if (!std::isfinite(quote.market_price) ||
            quote.market_price < 0.0)
        {
            throw std::invalid_argument(
                "Swaption market prices must be finite and non-negative.");
        }

        if (quote.type != SwaptionType::Payer &&
            quote.type != SwaptionType::Receiver)
        {
            throw std::invalid_argument(
                "Invalid swaption type.");
        }

        if (quote.payment_times.empty())
        {
            throw std::invalid_argument(
                "Swaption payment schedules cannot be empty.");
        }

        for (std::size_t i = 0;
             i < quote.payment_times.size();
             ++i)
        {
            if (!std::isfinite(quote.payment_times[i]) ||
                quote.payment_times[i] <= quote.expiry)
            {
                throw std::invalid_argument(
                    "Swaption payment times must be finite "
                    "and later than expiry.");
            }

            if (i > 0 &&
                quote.payment_times[i] <= quote.payment_times[i - 1])
            {
                throw std::invalid_argument(
                    "Swaption payment times must be strictly increasing.");
            }
        }
    }
}

void validate_bounds(
    const ParameterBounds& bounds,
    bool require_positive_long_run_rate)
{
    for (std::size_t i = 0; i < 3; ++i)
    {
        if (!std::isfinite(bounds.lower[i]) ||
            !std::isfinite(bounds.upper[i]) ||
            bounds.upper[i] <= bounds.lower[i] ||
            !std::isfinite(bounds.upper[i] - bounds.lower[i]))
        {
            throw std::invalid_argument(
                "Calibration bounds must be finite and have "
                "strictly positive finite widths.");
        }
    }

    if (bounds.lower[0] <= 0.0)
    {
        throw std::invalid_argument(
            "The minimum mean-reversion rate must be positive.");
    }

    if (bounds.lower[2] < 0.0)
    {
        throw std::invalid_argument(
            "The minimum volatility cannot be negative.");
    }

    if (require_positive_long_run_rate &&
        bounds.lower[1] <= 0.0)
    {
        throw std::invalid_argument(
            "The minimum CIR long-run rate must be positive.");
    }
}

Point normalize_parameters(
    const Point& parameters,
    const ParameterBounds& bounds)
{
    Point normalized{};

    for (std::size_t i = 0; i < 3; ++i)
    {
        if (!std::isfinite(parameters[i]) ||
            parameters[i] < bounds.lower[i] ||
            parameters[i] > bounds.upper[i])
        {
            throw std::invalid_argument(
                "Initial parameters must lie within the calibration bounds.");
        }

        normalized[i] =
            (parameters[i] - bounds.lower[i])
            / (bounds.upper[i] - bounds.lower[i]);
    }

    return normalized;
}

Point denormalize_parameters(
    const Point& normalized,
    const ParameterBounds& bounds)
{
    Point parameters{};

    for (std::size_t i = 0; i < 3; ++i)
    {
        parameters[i] =
            bounds.lower[i]
            + normalized[i] * (bounds.upper[i] - bounds.lower[i]);
    }

    return parameters;
}

void make_coupon_bond_cash_flows(
    const SwaptionMarketQuote& quote,
    std::vector<double>& cash_flows)
{
    cash_flows.resize(quote.payment_times.size());

    double previous_time = quote.expiry;

    for (std::size_t i = 0; i < quote.payment_times.size(); ++i)
    {
        const double accrual =
            quote.payment_times[i] - previous_time;

        cash_flows[i] =
            quote.notional * quote.fixed_rate * accrual;

        if (i + 1 == quote.payment_times.size())
            cash_flows[i] += quote.notional;

        previous_time = quote.payment_times[i];
    }
}

template <typename PricingFunction>
double swaption_objective(
    const Point& normalized,
    const ParameterBounds& bounds,
    const std::vector<SwaptionMarketQuote>& quotes,
    PricingFunction&& pricing_function)
{
    for (double coordinate : normalized)
    {
        if (!std::isfinite(coordinate) ||
            coordinate < 0.0 || coordinate > 1.0)
        {
            return std::numeric_limits<double>::infinity();
        }
    }

    const Point parameters =
        denormalize_parameters(normalized, bounds);

    double squared_error_sum = 0.0;

    try
    {
        for (const auto& quote : quotes)
        {
            std::vector<double> cash_flows;
            make_coupon_bond_cash_flows(quote, cash_flows);

            const double model_price = pricing_function(
                quote,
                cash_flows,
                parameters);

            if (!std::isfinite(model_price) || model_price < 0.0)
            {
                return std::numeric_limits<double>::infinity();
            }

            const double normalized_error =
                (model_price - quote.market_price) / quote.notional;

            squared_error_sum +=
                normalized_error * normalized_error;

            if (!std::isfinite(squared_error_sum))
            {
                return std::numeric_limits<double>::infinity();
            }
        }
    }
    catch (const std::exception&)
    {
        return std::numeric_limits<double>::infinity();
    }

    return squared_error_sum / static_cast<double>(quotes.size());
}

template <typename Parameters, typename PricingFunction>
InterestRateCalibrationResult<Parameters> calibrate_swaptions(
    double initial_rate,
    const std::vector<SwaptionMarketQuote>& quotes,
    const Point& initial_parameters,
    const ParameterBounds& bounds,
    const InterestRateCalibrationOptions& options,
    PricingFunction&& pricing_function)
{
    validate_quotes(quotes);
   
    const Point normalized_initial =
        normalize_parameters(initial_parameters, bounds);

    const calibration_detail::OptimizerOptions optimizer_options{
        options.max_iterations,
        options.tolerance
    };

    auto objective = [&](const Point& normalized)
    {
        return swaption_objective(
            normalized,
            bounds,
            quotes,
            [&](const SwaptionMarketQuote& quote,
                const std::vector<double>& cash_flows,
                const Point& parameters)
            {
                return pricing_function(
                    initial_rate,
                    quote,
                    cash_flows,
                    parameters);
            });
    };

    // Multi-start optimization improves robustness against local
    // minima and poor initial guesses.
    auto best_result = calibration_detail::nelder_mead(
        normalized_initial,
        objective,
        optimizer_options);

    constexpr std::array<double, 3> starting_levels{
        0.2, 0.5, 0.8
    };

    for (double x : starting_levels)
    {
        for (double y : starting_levels)
        {
            for (double z : starting_levels)
            {
                const Point starting_point{x, y, z};

                const auto candidate =
                    calibration_detail::nelder_mead(
                        starting_point,
                        objective,
                        optimizer_options);

                if (candidate.objective < best_result.objective)
                {
                    best_result = candidate;
                }
            }
        }
    }

    const Point calibrated =
        denormalize_parameters(best_result.point, bounds);

    return {
        Parameters{
            calibrated[0],
            calibrated[1],
            calibrated[2]
        },
        std::sqrt(best_result.objective),
        best_result.iterations,
        best_result.converged
    };
}

} // namespace

InterestRateCalibrationResult<VasicekParameters>
calibrate_vasicek_swaptions(
    double initial_rate,
    const std::vector<SwaptionMarketQuote>& market_quotes,
    const VasicekParameters& initial_guess,
    const VasicekCalibrationBounds& bounds,
    const InterestRateCalibrationOptions& options)
{
    if (!std::isfinite(initial_rate))
    {
        throw std::invalid_argument(
            "Initial Vasicek short rate must be finite.");
    }

    const ParameterBounds parameter_bounds{
        {
            bounds.min_mean_reversion_rate,
            bounds.min_long_run_rate,
            bounds.min_volatility
        },
        {
            bounds.max_mean_reversion_rate,
            bounds.max_long_run_rate,
            bounds.max_volatility
        }
    };

    const Point initial_parameters{
        initial_guess.mean_reversion_rate,
        initial_guess.long_run_rate,
        initial_guess.volatility
    };

    auto pricing_function = [](
        double rate,
        const SwaptionMarketQuote& quote,
        const std::vector<double>& cash_flows,
        const Point& p)
    {
        const VasicekParameters parameters{p[0], p[1], p[2]};

        if (quote.type == SwaptionType::Payer)
        {
            return vasicek_coupon_bond_put_price(
                rate,
                quote.expiry,
                quote.payment_times,
                cash_flows,
                quote.notional,
                parameters);
        }

        return vasicek_coupon_bond_call_price(
            rate,
            quote.expiry,
            quote.payment_times,
            cash_flows,
            quote.notional,
            parameters);
    };

    validate_bounds(parameter_bounds, false);

    return calibrate_swaptions<VasicekParameters>(
        initial_rate,
        market_quotes,
        initial_parameters,
        parameter_bounds,
        options,
        pricing_function);
}

InterestRateCalibrationResult<CIRParameters>
calibrate_cir_swaptions(
    double initial_rate,
    const std::vector<SwaptionMarketQuote>& market_quotes,
    const CIRParameters& initial_guess,
    const CIRCalibrationBounds& bounds,
    const InterestRateCalibrationOptions& options)
{
    if (!std::isfinite(initial_rate) || initial_rate < 0.0)
    {
        throw std::invalid_argument(
            "Initial CIR short rate must be finite and non-negative.");
    }

    const ParameterBounds parameter_bounds{
        {
            bounds.min_mean_reversion_rate,
            bounds.min_long_run_rate,
            bounds.min_volatility
        },
        {
            bounds.max_mean_reversion_rate,
            bounds.max_long_run_rate,
            bounds.max_volatility
        }
    };

    const Point initial_parameters{
        initial_guess.mean_reversion_rate,
        initial_guess.long_run_rate,
        initial_guess.volatility
    };

    auto pricing_function = [](
        double rate,
        const SwaptionMarketQuote& quote,
        const std::vector<double>& cash_flows,
        const Point& p)
    {
        const CIRParameters parameters{p[0], p[1], p[2]};

        if (quote.type == SwaptionType::Payer)
        {
            return cir_coupon_bond_put_price(
                rate,
                quote.expiry,
                quote.payment_times,
                cash_flows,
                quote.notional,
                parameters);
        }

        return cir_coupon_bond_call_price(
            rate,
            quote.expiry,
            quote.payment_times,
            cash_flows,
            quote.notional,
            parameters);
    };

    validate_bounds(parameter_bounds, true);
    
    return calibrate_swaptions<CIRParameters>(
        initial_rate,
        market_quotes,
        initial_parameters,
        parameter_bounds,
        options,
        pricing_function);
}

} // namespace quant
