#include "quant/coupon_bond_options.hpp"

#include "quant/bond_options.hpp"
#include "coupon_bond_options_common.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace quant {
namespace {

double vasicek_coupon_bond_option_price(
    double initial_rate,
    double option_expiry,
    const std::vector<double>& payment_times,
    const std::vector<double>& cash_flows,
    double strike,
    const VasicekParameters& parameters,
    bool is_call)
{
    detail::validate_coupon_bond_option_inputs(
        option_expiry, payment_times, cash_flows, strike);

    if (!std::isfinite(initial_rate))
        throw std::invalid_argument(
            "Initial rate must be finite.");

    // At expiry, the coupon-bond value is a decreasing function
    // of the short rate. Find the rate at which it equals the strike.
    const auto bond_value_at_expiry = [&](double rate) {
        double value = 0.0;

        for (std::size_t i = 0; i < payment_times.size(); ++i) {
            value += cash_flows[i] *
                vasicek_zero_coupon_bond_price(
                    rate,
                    payment_times[i] - option_expiry,
                    parameters);
        }

        return value;
    };

    const auto objective = [&](double rate) {
        return bond_value_at_expiry(rate) - strike;
    };

    // Find a bracket around the critical short rate.
    // The coupon-bond value decreases monotonically with the rate.
    double lower = initial_rate - 0.05;
    double upper = initial_rate + 0.05;
    double lower_value = objective(lower);
    double upper_value = objective(upper);
    double step = 0.05;

    for (int i = 0; i < 100 && lower_value < 0.0; ++i) {
        step *= 2.0;
        lower = initial_rate - step;
        lower_value = objective(lower);
    }

    step = 0.05;

    for (int i = 0; i < 100 && upper_value > 0.0; ++i) {
        step *= 2.0;
        upper = initial_rate + step;
        upper_value = objective(upper);
    }

    if (!std::isfinite(lower_value) || !std::isfinite(upper_value) ||
        lower_value < 0.0 || upper_value > 0.0)
        throw std::runtime_error(
            "Unable to bracket the Vasicek coupon-bond critical rate.");

    const double critical_rate =
        detail::bisect_root(objective, lower, upper);

    // Jamshidian decomposition: each coupon-bond option is
    // a weighted sum of zero-coupon bond options.
    double price = 0.0;

    for (std::size_t i = 0; i < payment_times.size(); ++i) {
        const double zero_coupon_strike =
            vasicek_zero_coupon_bond_price(
                critical_rate,
                payment_times[i] - option_expiry,
                parameters);

        const double component_price = is_call
            ? vasicek_zero_coupon_bond_call_price(
                initial_rate,
                option_expiry,
                payment_times[i],
                zero_coupon_strike,
                parameters)
            : vasicek_zero_coupon_bond_put_price(
                initial_rate,
                option_expiry,
                payment_times[i],
                zero_coupon_strike,
                parameters);

        price += cash_flows[i] * component_price;
    }

    return price;
}

} // namespace

double vasicek_coupon_bond_call_price(
    double initial_rate,
    double option_expiry,
    const std::vector<double>& payment_times,
    const std::vector<double>& cash_flows,
    double strike,
    const VasicekParameters& parameters)
{
    return vasicek_coupon_bond_option_price(
        initial_rate, option_expiry,
        payment_times, cash_flows,
        strike, parameters, true);
}

double vasicek_coupon_bond_put_price(
    double initial_rate,
    double option_expiry,
    const std::vector<double>& payment_times,
    const std::vector<double>& cash_flows,
    double strike,
    const VasicekParameters& parameters)
{
    return vasicek_coupon_bond_option_price(
        initial_rate, option_expiry,
        payment_times, cash_flows,
        strike, parameters, false);
}


namespace {

double cir_coupon_bond_option_price(
    double initial_rate,
    double option_expiry,
    const std::vector<double>& payment_times,
    const std::vector<double>& cash_flows,
    double strike,
    const CIRParameters& parameters,
    bool is_call)
{
    detail::validate_coupon_bond_option_inputs(
        option_expiry, payment_times, cash_flows, strike);

    if (!std::isfinite(initial_rate) || initial_rate < 0.0)
        throw std::invalid_argument(
            "Initial CIR rate must be finite and non-negative.");

    // Validate model parameters and calculate the maximum possible
    // coupon-bond value at expiry, attained at a zero short rate.
    const auto bond_value_at_expiry = [&](double rate) {
        double value = 0.0;

        for (std::size_t i = 0; i < payment_times.size(); ++i) {
            value += cash_flows[i] *
                cir_zero_coupon_bond_price(
                    rate,
                    payment_times[i] - option_expiry,
                    parameters);
        }

        return value;
    };

    const double maximum_bond_value = bond_value_at_expiry(0.0);

    const auto objective = [&](double rate) {
        return bond_value_at_expiry(rate) - strike;
    };

    const double lower_value = maximum_bond_value - strike;

    // If the strike is above the maximum possible bond value,
    // the call is worthless. Obtain the put from put-call parity.
    if (lower_value < 0.0) {
        if (is_call)
            return 0.0;

        double current_bond_value = 0.0;

        for (std::size_t i = 0; i < payment_times.size(); ++i) {
            current_bond_value += cash_flows[i] *
                cir_zero_coupon_bond_price(
                    initial_rate,
                    payment_times[i],
                    parameters);
        }

        const double discount_to_expiry =
            cir_zero_coupon_bond_price(
                initial_rate, option_expiry, parameters);

        return strike * discount_to_expiry - current_bond_value;
    }

    // Find a non-negative upper bound for the critical short rate.
    double upper = std::max(
        {initial_rate, parameters.long_run_rate, 0.05}) + 0.05;

    double upper_value = objective(upper);
    double step = 0.05;

    for (int i = 0; i < 100 && upper_value > 0.0; ++i) {
        step *= 2.0;
        upper = std::max(
            {initial_rate, parameters.long_run_rate, 0.05}) + step;
        upper_value = objective(upper);
    }

    if (!std::isfinite(upper_value) || upper_value > 0.0)
        throw std::runtime_error(
            "Unable to bracket the CIR coupon-bond critical rate.");

    const double critical_rate =
        detail::bisect_root(objective, 0.0, upper);

    // Jamshidian decomposition into zero-coupon bond options.
    double price = 0.0;

    for (std::size_t i = 0; i < payment_times.size(); ++i) {
        const double zero_coupon_strike =
            cir_zero_coupon_bond_price(
                critical_rate,
                payment_times[i] - option_expiry,
                parameters);

        const double component_price = is_call
            ? cir_zero_coupon_bond_call_price(
                initial_rate,
                option_expiry,
                payment_times[i],
                zero_coupon_strike,
                parameters)
            : cir_zero_coupon_bond_put_price(
                initial_rate,
                option_expiry,
                payment_times[i],
                zero_coupon_strike,
                parameters);

        price += cash_flows[i] * component_price;
    }

    return price;
}

} // namespace

double cir_coupon_bond_call_price(
    double initial_rate,
    double option_expiry,
    const std::vector<double>& payment_times,
    const std::vector<double>& cash_flows,
    double strike,
    const CIRParameters& parameters)
{
    return cir_coupon_bond_option_price(
        initial_rate, option_expiry,
        payment_times, cash_flows,
        strike, parameters, true);
}

double cir_coupon_bond_put_price(
    double initial_rate,
    double option_expiry,
    const std::vector<double>& payment_times,
    const std::vector<double>& cash_flows,
    double strike,
    const CIRParameters& parameters)
{
    return cir_coupon_bond_option_price(
        initial_rate, option_expiry,
        payment_times, cash_flows,
        strike, parameters, false);
}

} // namespace quant
