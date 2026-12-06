#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace quant {

struct VasicekParameters
{
    double mean_reversion_rate;
    double long_run_rate;
    double volatility;
};

struct VasicekPathPoint
{
    double time;
    double short_rate;
};

// Simulate a Vasicek short-rate path using exact Gaussian transitions.
std::vector<VasicekPathPoint> simulate_vasicek_path(
    double initial_rate,
    double maturity,
    std::size_t steps,
    const VasicekParameters& parameters,
    std::uint64_t seed = 42
);

// Analytical expected short rate at time t.
double vasicek_expected_rate(
    double initial_rate,
    double time,
    const VasicekParameters& parameters
);

// Analytical short-rate variance at time t.
double vasicek_rate_variance(
    double time,
    const VasicekParameters& parameters
);

// Analytical price of a zero-coupon bond with maturity T.
double vasicek_zero_coupon_bond_price(
    double initial_rate,
    double maturity,
    const VasicekParameters& parameters
);

} // namespace quant
