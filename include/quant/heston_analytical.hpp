#pragma once

#include "quant/heston.hpp"

#include <cstddef>

namespace quant {

double heston_european_call(
    double spot,
    double strike,
    double rate,
    double dividend_yield,
    double maturity,
    const HestonParameters& parameters,
    std::size_t integration_steps = 10000,
    double integration_upper = 200.0
);

double heston_european_put(
    double spot,
    double strike,
    double rate,
    double dividend_yield,
    double maturity,
    const HestonParameters& parameters,
    std::size_t integration_steps = 10000,
    double integration_upper = 200.0
);

} // namespace quant