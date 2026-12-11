#include "quant/interest_rate_calibration.hpp"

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

void validate_curve(const ZeroCouponYieldCurve& curve)
{
    const std::size_t count = curve.maturities.size();

    if (count < 3 ||
        curve.continuously_compounded_yields.size() != count)
    {
        throw std::invalid_argument(
            "The yield curve must contain at least three matching "
            "maturities and yields.");
    }

    std::vector<double> sorted_maturities = curve.maturities;

    for (std::size_t i = 0; i < count; ++i)
    {
        if (!std::isfinite(curve.maturities[i]) ||
            curve.maturities[i] <= 0.0)
        {
            throw std::invalid_argument(
                "Yield-curve maturities must be finite and positive.");
        }

        if (!std::isfinite(
                curve.continuously_compounded_yields[i]))
        {
            throw std::invalid_argument(
                "Market yields must be finite.");
        }
    }

    std::sort(
        sorted_maturities.begin(),
        sorted_maturities.end());

    if (std::adjacent_find(
            sorted_maturities.begin(),
            sorted_maturities.end()) != sorted_maturities.end())
    {
        throw std::invalid_argument(
            "Yield-curve maturities must be distinct.");
    }
}

void validate_bounds(const ParameterBounds& bounds)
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

template <typename PriceFunction>
double yield_curve_objective(
    const Point& normalized,
    const ParameterBounds& bounds,
    const ZeroCouponYieldCurve& market_curve,
    PriceFunction&& price_function)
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
        for (std::size_t i = 0;
             i < market_curve.maturities.size();
             ++i)
        {
            const double maturity = market_curve.maturities[i];

            const double price = price_function(
                parameters, maturity);

            if (!std::isfinite(price) || price <= 0.0)
            {
                return std::numeric_limits<double>::infinity();
            }

            const double model_yield =
                -std::log(price) / maturity;

            if (!std::isfinite(model_yield))
            {
                return std::numeric_limits<double>::infinity();
            }

            const double difference =
                model_yield
                - market_curve.continuously_compounded_yields[i];

            squared_error_sum += difference * difference;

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

    return squared_error_sum
        / static_cast<double>(market_curve.maturities.size());
}

template <typename Parameters, typename PriceFunction>
InterestRateCalibrationResult<Parameters> calibrate_model(
    const ZeroCouponYieldCurve& market_curve,
    const Point& initial_parameters,
    const ParameterBounds& bounds,
    const InterestRateCalibrationOptions& options,
    PriceFunction&& price_function)
{
    validate_curve(market_curve);
    validate_bounds(bounds);

    const Point normalized_initial =
        normalize_parameters(initial_parameters, bounds);

    const calibration_detail::OptimizerOptions optimizer_options{
        options.max_iterations,
        options.tolerance
    };

    auto objective = [&](const Point& normalized)
    {
        return yield_curve_objective(
            normalized,
            bounds,
            market_curve,
            price_function);
    };

    const auto optimizer_result =
        calibration_detail::nelder_mead(
            normalized_initial,
            objective,
            optimizer_options);

    const Point calibrated_parameters =
        denormalize_parameters(
            optimizer_result.point, bounds);

    return {
        Parameters{
            calibrated_parameters[0],
            calibrated_parameters[1],
            calibrated_parameters[2]
        },
        std::sqrt(optimizer_result.objective),
        optimizer_result.iterations,
        optimizer_result.converged
    };
}

} // namespace

InterestRateCalibrationResult<VasicekParameters>
calibrate_vasicek(
    double initial_rate,
    const ZeroCouponYieldCurve& market_curve,
    const VasicekParameters& initial_guess,
    const VasicekCalibrationBounds& bounds,
    const InterestRateCalibrationOptions& options)
{
    if (!std::isfinite(initial_rate))
    {
        throw std::invalid_argument(
            "Initial short rate must be finite.");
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

    auto price_function = [initial_rate](
        const Point& p, double maturity)
    {
        return vasicek_zero_coupon_bond_price(
            initial_rate,
            maturity,
            VasicekParameters{p[0], p[1], p[2]});
    };

    return calibrate_model<VasicekParameters>(
        market_curve,
        initial_parameters,
        parameter_bounds,
        options,
        price_function);
}

InterestRateCalibrationResult<CIRParameters>
calibrate_cir(
    double initial_rate,
    const ZeroCouponYieldCurve& market_curve,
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

    if (parameter_bounds.lower[1] <= 0.0)
    {
        throw std::invalid_argument(
            "The minimum CIR long-run rate must be positive.");
    }

    const Point initial_parameters{
        initial_guess.mean_reversion_rate,
        initial_guess.long_run_rate,
        initial_guess.volatility
    };

    auto price_function = [initial_rate](
        const Point& p, double maturity)
    {
        return cir_zero_coupon_bond_price(
            initial_rate,
            maturity,
            CIRParameters{p[0], p[1], p[2]});
    };

    return calibrate_model<CIRParameters>(
        market_curve,
        initial_parameters,
        parameter_bounds,
        options,
        price_function);
}

} // namespace quant
