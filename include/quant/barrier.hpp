#pragma once

#include "quant/binomial.hpp"
#include "quant/monte_carlo.hpp"

#include <cstdint>

namespace quant {

enum class BarrierType
{
    UpAndOut,
    DownAndOut,
    UpAndIn,
    DownAndIn
};

MonteCarloResult barrier_option_price(
    double spot,
    double strike,
    double barrier,
    double rate,
    double volatility,
    double maturity,
    std::uint64_t monitoring_steps,
    std::uint64_t simulations,
    OptionType option_type,
    BarrierType barrier_type,
    std::uint64_t seed = 42,
    bool antithetic_variates = false
);

}
