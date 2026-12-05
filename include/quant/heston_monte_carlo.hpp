#pragma once

#include "quant/binomial.hpp"
#include "quant/heston.hpp"
#include "quant/monte_carlo.hpp"

#include <cstdint>

namespace quant {

MonteCarloResult heston_monte_carlo_price(
    double spot,
    double strike,
    double rate,
    double dividend_yield,
    double maturity,
    std::uint64_t simulations,
    std::size_t steps,
    OptionType option_type,
    const HestonParameters& parameters,
    std::uint64_t seed = 42,
    bool antithetic_variates = false
);

} // namespace quant
