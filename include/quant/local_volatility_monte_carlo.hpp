#pragma once

#include "quant/binomial.hpp"
#include "quant/local_volatility.hpp"
#include "quant/monte_carlo.hpp"

#include <cstdint>

namespace quant {

MonteCarloResult local_volatility_monte_carlo_price(
    double spot,
    double strike,
    double rate,
    double dividend_yield,
    double maturity,
    std::uint64_t simulations,
    OptionType option_type,
    const LocalVolatilitySurface& local_surface,
    int time_steps,
    std::uint64_t seed = 42,
    bool antithetic_variates = false
);

} // namespace quant