#include "quant/interest_rate_derivative_risk.hpp"

#include "swaption_pricing_common.hpp"

#include <cmath>
#include <stdexcept>

namespace quant {
namespace {

void validate_quote(const SwaptionMarketQuote& quote)
{
    if (!std::isfinite(quote.expiry) || quote.expiry < 0.0) {
        throw std::invalid_argument("Swaption expiry must be finite and non-negative");
    }

    if (!std::isfinite(quote.fixed_rate) || quote.fixed_rate <= 0.0) {
        throw std::invalid_argument("Swaption fixed rate must be finite and positive");
    }

    if (!std::isfinite(quote.notional) || quote.notional <= 0.0) {
        throw std::invalid_argument("Swaption notional must be finite and positive");
    }

    if (quote.payment_times.empty()) {
        throw std::invalid_argument("Swaption payment schedule must not be empty");
    }

    double previous_time = quote.expiry;

    for (double payment_time : quote.payment_times) {
        if (!std::isfinite(payment_time) || payment_time <= previous_time) {
            throw std::invalid_argument(
                "Swaption payment times must be finite, increasing, and after expiry");
        }

        previous_time = payment_time;
    }

    if (quote.type != SwaptionType::Payer &&
        quote.type != SwaptionType::Receiver) {
        throw std::invalid_argument("Invalid swaption type");
    }
}

void validate_options(const SwaptionSensitivityOptions& options)
{
    if (!std::isfinite(options.mean_reversion_step) ||
        options.mean_reversion_step <= 0.0 ||
        !std::isfinite(options.long_run_rate_step) ||
        options.long_run_rate_step <= 0.0 ||
        !std::isfinite(options.volatility_step) ||
        options.volatility_step <= 0.0) {
        throw std::invalid_argument(
            "All swaption sensitivity steps must be finite and positive");
    }
}

double checked_price(double price)
{
    if (!std::isfinite(price) || price < 0.0) {
        throw std::runtime_error("Swaption repricing returned an invalid price");
    }

    return price;
}

template <typename PricingFunction>
double finite_difference(
    double value,
    double step,
    bool has_lower_bound,
    double lower_bound,
    const PricingFunction& price)
{
    const double base_price = checked_price(price(value));

    if (!has_lower_bound || value - step > lower_bound) {
        const double up = checked_price(price(value + step));
        const double down = checked_price(price(value - step));
        return (up - down) / (2.0 * step);
    }

    const double up = checked_price(price(value + step));
    return (up - base_price) / step;
}

void validate_sensitivity(double sensitivity)
{
    if (!std::isfinite(sensitivity)) {
        throw std::overflow_error("Swaption sensitivity is not finite");
    }
}

} // namespace

SwaptionModelSensitivities vasicek_swaption_model_sensitivities(
    double initial_rate,
    const SwaptionMarketQuote& quote,
    const VasicekParameters& parameters,
    const SwaptionSensitivityOptions& options)
{
    validate_quote(quote);
    validate_options(options);

    if (!std::isfinite(initial_rate) ||
        !std::isfinite(parameters.mean_reversion_rate) ||
        parameters.mean_reversion_rate <= 0.0 ||
        !std::isfinite(parameters.long_run_rate) ||
        !std::isfinite(parameters.volatility) ||
        parameters.volatility < 0.0) {
        throw std::invalid_argument("Invalid Vasicek swaption inputs");
    }

    const auto price = [&](const VasicekParameters& p) {
        return checked_price(detail::price_vasicek_swaption(
            initial_rate, quote, p));
    };

    const double base_price = price(parameters);

    const double kappa_sensitivity = finite_difference(
        parameters.mean_reversion_rate,
        options.mean_reversion_step,
        true,
        0.0,
        [&](double value) {
            auto bumped = parameters;
            bumped.mean_reversion_rate = value;
            return price(bumped);
        });

    const double theta_sensitivity = finite_difference(
        parameters.long_run_rate,
        options.long_run_rate_step,
        false,
        0.0,
        [&](double value) {
            auto bumped = parameters;
            bumped.long_run_rate = value;
            return price(bumped);
        });

    const double sigma_sensitivity = finite_difference(
        parameters.volatility,
        options.volatility_step,
        true,
        0.0,
        [&](double value) {
            auto bumped = parameters;
            bumped.volatility = value;
            return price(bumped);
        });

    validate_sensitivity(kappa_sensitivity);
    validate_sensitivity(theta_sensitivity);
    validate_sensitivity(sigma_sensitivity);

    return {
        base_price,
        kappa_sensitivity,
        theta_sensitivity,
        sigma_sensitivity
    };
}

SwaptionModelSensitivities cir_swaption_model_sensitivities(
    double initial_rate,
    const SwaptionMarketQuote& quote,
    const CIRParameters& parameters,
    const SwaptionSensitivityOptions& options)
{
    validate_quote(quote);
    validate_options(options);

    if (!std::isfinite(initial_rate) || initial_rate < 0.0 ||
        !std::isfinite(parameters.mean_reversion_rate) ||
        parameters.mean_reversion_rate <= 0.0 ||
        !std::isfinite(parameters.long_run_rate) ||
        parameters.long_run_rate <= 0.0 ||
        !std::isfinite(parameters.volatility) ||
        parameters.volatility < 0.0) {
        throw std::invalid_argument("Invalid CIR swaption inputs");
    }

    const auto price = [&](const CIRParameters& p) {
        return checked_price(detail::price_cir_swaption(
            initial_rate, quote, p));
    };

    const double base_price = price(parameters);

    const double kappa_sensitivity = finite_difference(
        parameters.mean_reversion_rate,
        options.mean_reversion_step,
        true,
        0.0,
        [&](double value) {
            auto bumped = parameters;
            bumped.mean_reversion_rate = value;
            return price(bumped);
        });

    const double theta_sensitivity = finite_difference(
        parameters.long_run_rate,
        options.long_run_rate_step,
        true,
        0.0,
        [&](double value) {
            auto bumped = parameters;
            bumped.long_run_rate = value;
            return price(bumped);
        });

    const double sigma_sensitivity = finite_difference(
        parameters.volatility,
        options.volatility_step,
        true,
        0.0,
        [&](double value) {
            auto bumped = parameters;
            bumped.volatility = value;
            return price(bumped);
        });

    validate_sensitivity(kappa_sensitivity);
    validate_sensitivity(theta_sensitivity);
    validate_sensitivity(sigma_sensitivity);

    return {
        base_price,
        kappa_sensitivity,
        theta_sensitivity,
        sigma_sensitivity
    };
}

} // namespace quant
