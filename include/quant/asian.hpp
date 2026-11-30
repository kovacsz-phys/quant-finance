#pragma once

#include "quant/binomial.hpp"

#include <cstdint>

namespace quant {

struct AsianOptionResult
{
    double price;
    double standard_error;
    double confidence_interval_lower;
    double confidence_interval_upper;
    std::uint64_t simulations;
    double control_variate_coefficient;
};

AsianOptionResult asian_option_price(
    double spot,
    double strike,
    double rate,
    double volatility,
    double maturity,
    std::uint64_t monitoring_steps,
    std::uint64_t simulations,
    OptionType option_type,
    std::uint64_t seed = 42,
    bool antithetic_variates = false
);

AsianOptionResult asian_option_price_control_variate(
    double spot,
    double strike,
    double rate,
    double volatility,
    double maturity,
    std::uint64_t monitoring_steps,
    std::uint64_t simulations,
    OptionType option_type,
    std::uint64_t seed = 42,
    bool antithetic_variates = false
);

double geometric_asian_option_price(
    double spot,
    double strike,
    double rate,
    double volatility,
    double maturity,
    std::uint64_t monitoring_steps,
    OptionType option_type
);

} // namespace quant