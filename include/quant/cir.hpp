#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace quant {

struct CIRParameters
{
    double mean_reversion_rate;
    double long_run_rate;
    double volatility;
};

struct CIRPathPoint
{
    double time;
    double short_rate;
};

// Simulate a CIR short-rate path using exact transition sampling.
std::vector<CIRPathPoint> simulate_cir_path(
    double initial_rate,
    double maturity,
    std::size_t steps,
    const CIRParameters& parameters,
    std::uint64_t seed = 42
);

// Analytical expected short rate at time t.
double cir_expected_rate(
    double initial_rate,
    double time,
    const CIRParameters& parameters
);

// Analytical short-rate variance at time t.
double cir_rate_variance(
    double initial_rate,
    double time,
    const CIRParameters& parameters
);

// Analytical price of a zero-coupon bond with maturity T.
double cir_zero_coupon_bond_price(
    double initial_rate,
    double maturity,
    const CIRParameters& parameters
);

// Check the Feller condition: 2*kappa*theta >= sigma^2.
bool cir_satisfies_feller_condition(const CIRParameters& parameters);

} // namespace quant
