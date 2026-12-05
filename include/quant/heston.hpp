#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace quant {

struct HestonParameters
{
    double initial_variance;
    double mean_reversion_rate;
    double long_run_variance;
    double volatility_of_variance;
    double correlation;
};

struct HestonPathPoint
{
    double time;
    double asset_price;
    double variance;
};

std::vector<HestonPathPoint> simulate_heston_path(
    double spot,
    double rate,
    double dividend_yield,
    double maturity,
    std::size_t steps,
    const HestonParameters& parameters,
    std::uint64_t seed = 42
);

} // namespace quant
