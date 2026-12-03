#pragma once

#include "quant/binomial.hpp"

#include <cstddef>

namespace quant {

enum class FiniteDifferenceScheme
{
    ExplicitEuler,
    ImplicitEuler,
    CrankNicolson
};

struct FiniteDifferenceResult
{
    double price;
    double log_price_step;
    double time_step;
    std::size_t log_price_steps;
    std::size_t time_steps;
};

FiniteDifferenceResult finite_difference_price(
    double spot,
    double strike,
    double rate,
    double volatility,
    double maturity,
    OptionType option_type,
    FiniteDifferenceScheme scheme,
    std::size_t log_price_steps,
    std::size_t time_steps,
    ExerciseStyle exercise_style = ExerciseStyle::European
);

} // namespace quant
