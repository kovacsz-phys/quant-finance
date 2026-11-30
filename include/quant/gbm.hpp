#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace quant {

std::vector<double> simulate_gbm_path(
    double spot,
    double rate,
    double volatility,
    double maturity,
    std::size_t steps,
    std::uint64_t seed = 42
);

} // namespace quant