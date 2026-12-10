#pragma once

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace quant::detail {

inline void validate_coupon_bond_option_inputs(
    double option_expiry,
    const std::vector<double>& payment_times,
    const std::vector<double>& cash_flows,
    double strike)
{
    if (!std::isfinite(option_expiry) || option_expiry < 0.0)
        throw std::invalid_argument(
            "Option expiry must be finite and non-negative.");

    if (!std::isfinite(strike) || strike <= 0.0)
        throw std::invalid_argument(
            "Strike must be finite and positive.");

    if (payment_times.empty() ||
        payment_times.size() != cash_flows.size())
        throw std::invalid_argument(
            "Payment times and cash flows must have equal, non-zero sizes.");

    for (std::size_t i = 0; i < payment_times.size(); ++i) {
        if (!std::isfinite(payment_times[i]) ||
            payment_times[i] <= option_expiry)
            throw std::invalid_argument(
                "Payment dates must be finite and later than option expiry.");

        if (!std::isfinite(cash_flows[i]) || cash_flows[i] <= 0.0)
            throw std::invalid_argument(
                "Cash flows must be finite and positive.");

        if (i > 0 && payment_times[i] <= payment_times[i - 1])
            throw std::invalid_argument(
                "Payment dates must be strictly increasing.");
    }
}

template <typename Function>
inline double bisect_root(
    Function&& function,
    double lower,
    double upper)
{
    const double f_lower = function(lower);
    const double f_upper = function(upper);

    if (!std::isfinite(f_lower) || !std::isfinite(f_upper) ||
        f_lower < 0.0 || f_upper > 0.0)
        throw std::runtime_error("Invalid root-finding bracket.");

    for (int i = 0; i < 200; ++i) {
        const double midpoint = lower + 0.5 * (upper - lower);
        const double f_midpoint = function(midpoint);

        if (!std::isfinite(f_midpoint))
            throw std::runtime_error(
                "Non-finite value during root finding.");

        if (std::abs(f_midpoint) < 1.0e-13 ||
            upper - lower <
                1.0e-13 * (1.0 + std::abs(midpoint)))
            return midpoint;

        if (f_midpoint > 0.0)
            lower = midpoint;
        else
            upper = midpoint;
    }

    throw std::runtime_error(
        "Coupon-bond critical-rate calculation did not converge.");
}

} // namespace quant::detail
