#include "quant/finite_difference.hpp"
#include "quant/black_scholes.hpp"

#include <gtest/gtest.h>

#include <stdexcept>
#include <array>
#include <cmath>

namespace {

constexpr double spot = 100.0;
constexpr double strike = 100.0;
constexpr double rate = 0.05;
constexpr double volatility = 0.20;
constexpr double maturity = 1.0;

constexpr std::size_t log_price_steps = 200;
constexpr std::size_t time_steps = 2000;

using quant::FiniteDifferenceScheme;
using quant::OptionType;
using quant::ExerciseStyle;

TEST(FiniteDifferenceTest, ExplicitEulerCallMatchesBlackScholes)
{
    const auto result = quant::finite_difference_price(
        spot, strike, rate, volatility, maturity,
        OptionType::Call,
        FiniteDifferenceScheme::ExplicitEuler,
        log_price_steps, time_steps);

    const double reference = quant::black_scholes_call(
        spot, strike, rate, volatility, maturity);

    EXPECT_NEAR(result.price, reference, 0.15);
    EXPECT_GT(result.log_price_step, 0.0);
    EXPECT_GT(result.time_step, 0.0);
}

TEST(FiniteDifferenceTest, ExplicitEulerPutMatchesBlackScholes)
{
    const auto result = quant::finite_difference_price(
        spot, strike, rate, volatility, maturity,
        OptionType::Put,
        FiniteDifferenceScheme::ExplicitEuler,
        log_price_steps, time_steps);

    const double reference = quant::black_scholes_put(
        spot, strike, rate, volatility, maturity);

    EXPECT_NEAR(result.price, reference, 0.15);
}

TEST(FiniteDifferenceTest, ImplicitEulerCallMatchesBlackScholes)
{
    const auto result = quant::finite_difference_price(
        spot, strike, rate, volatility, maturity,
        OptionType::Call,
        FiniteDifferenceScheme::ImplicitEuler,
        log_price_steps, time_steps);

    const double reference = quant::black_scholes_call(
        spot, strike, rate, volatility, maturity);

    EXPECT_NEAR(result.price, reference, 0.15);
}

TEST(FiniteDifferenceTest, ImplicitEulerPutMatchesBlackScholes)
{
    const auto result = quant::finite_difference_price(
        spot, strike, rate, volatility, maturity,
        OptionType::Put,
        FiniteDifferenceScheme::ImplicitEuler,
        log_price_steps, time_steps);

    const double reference = quant::black_scholes_put(
        spot, strike, rate, volatility, maturity);

    EXPECT_NEAR(result.price, reference, 0.15);
}

TEST(FiniteDifferenceTest, CrankNicolsonCallMatchesBlackScholes)
{
    const auto result = quant::finite_difference_price(
        spot, strike, rate, volatility, maturity,
        OptionType::Call,
        FiniteDifferenceScheme::CrankNicolson,
        log_price_steps, time_steps);

    const double reference = quant::black_scholes_call(
        spot, strike, rate, volatility, maturity);

    EXPECT_NEAR(result.price, reference, 0.15);
}

TEST(FiniteDifferenceTest, CrankNicolsonPutMatchesBlackScholes)
{
    const auto result = quant::finite_difference_price(
        spot, strike, rate, volatility, maturity,
        OptionType::Put,
        FiniteDifferenceScheme::CrankNicolson,
        log_price_steps, time_steps);

    const double reference = quant::black_scholes_put(
        spot, strike, rate, volatility, maturity);

    EXPECT_NEAR(result.price, reference, 0.15);
}

TEST(FiniteDifferenceTest, ExplicitEulerRejectsUnstableConfiguration)
{
    EXPECT_THROW(
        quant::finite_difference_price(
            spot, strike, rate, volatility, maturity,
            OptionType::Call,
            FiniteDifferenceScheme::ExplicitEuler,
            20, 1),
        std::invalid_argument);
}

TEST(FiniteDifferenceTest, RejectsInvalidSpot)
{
    EXPECT_THROW(
        quant::finite_difference_price(
            0.0, strike, rate, volatility, maturity,
            OptionType::Call,
            FiniteDifferenceScheme::CrankNicolson,
            log_price_steps, time_steps),
        std::invalid_argument);
}

TEST(FiniteDifferenceTest, RejectsInvalidGrid)
{
    EXPECT_THROW(
        quant::finite_difference_price(
            spot, strike, rate, volatility, maturity,
            OptionType::Call,
            FiniteDifferenceScheme::CrankNicolson,
            1, time_steps),
        std::invalid_argument);
}

TEST(FiniteDifferenceTest, RejectsVolatilityThatCausesOverflow)
{
    EXPECT_THROW(
        quant::finite_difference_price(
            spot, strike, rate, 1e200, maturity,
            OptionType::Call,
            FiniteDifferenceScheme::CrankNicolson,
            log_price_steps, time_steps),
        std::invalid_argument);
}

TEST(FiniteDifferenceTest, RejectsNonFiniteGridWidth)
{
    EXPECT_THROW(
        quant::finite_difference_price(
            spot, strike, 1e308, volatility, 2.0,
            OptionType::Call,
            FiniteDifferenceScheme::CrankNicolson,
            log_price_steps, time_steps),
        std::invalid_argument);
}

TEST(FiniteDifferenceTest, RejectsOverflowingStockPriceBoundary)
{
    EXPECT_THROW(
        quant::finite_difference_price(
            1e308, 1e308, rate, volatility, maturity,
            OptionType::Call,
            FiniteDifferenceScheme::CrankNicolson,
            log_price_steps, time_steps),
        std::invalid_argument);
}

TEST(FiniteDifferenceTest, RejectsInvalidVolatility)
{
    EXPECT_THROW(
        quant::finite_difference_price(
            spot, strike, rate, 0.0, maturity,
            OptionType::Call,
            FiniteDifferenceScheme::CrankNicolson,
            log_price_steps, time_steps),
        std::invalid_argument);
}

TEST(FiniteDifferenceTest, AllSchemesConvergeUnderGridRefinement)
{
    constexpr std::array<std::size_t, 3> grid_sizes = {
        50, 100, 200
    };

    constexpr std::array<FiniteDifferenceScheme, 3> schemes = {
        FiniteDifferenceScheme::ExplicitEuler,
        FiniteDifferenceScheme::ImplicitEuler,
        FiniteDifferenceScheme::CrankNicolson
    };

    const double call_reference = quant::black_scholes_call(
        spot, strike, rate, volatility, maturity);

    const double put_reference = quant::black_scholes_put(
        spot, strike, rate, volatility, maturity);

    for (const auto scheme : schemes) {
        double previous_call_error = 0.0;
        double previous_put_error = 0.0;

        for (std::size_t i = 0; i < grid_sizes.size(); ++i) {
            const std::size_t steps = grid_sizes[i];
            const std::size_t time_grid = steps * steps / 20;

            const auto call = quant::finite_difference_price(
                spot, strike, rate, volatility, maturity,
                OptionType::Call, scheme, steps, time_grid);

            const auto put = quant::finite_difference_price(
                spot, strike, rate, volatility, maturity,
                OptionType::Put, scheme, steps, time_grid);

            const double call_error =
                std::abs(call.price - call_reference);

            const double put_error =
                std::abs(put.price - put_reference);

            if (i > 0) {
                EXPECT_LT(call_error, previous_call_error);
                EXPECT_LT(put_error, previous_put_error);

                EXPECT_GT(previous_call_error / call_error, 3.0);
                EXPECT_GT(previous_put_error / put_error, 3.0);
            }

            previous_call_error = call_error;
            previous_put_error = put_error;
        }
    }
}

TEST(FiniteDifferenceTest, AmericanPutMatchesCRRBinomial)
{
    constexpr std::array<FiniteDifferenceScheme, 3> schemes = {
        FiniteDifferenceScheme::ExplicitEuler,
        FiniteDifferenceScheme::ImplicitEuler,
        FiniteDifferenceScheme::CrankNicolson
    };

    const double reference = quant::crr_binomial_price(
        spot, strike, rate, volatility, maturity,
        1000, OptionType::Put, ExerciseStyle::American);

    for (const auto scheme : schemes) {
        const auto result = quant::finite_difference_price(
            spot, strike, rate, volatility, maturity,
            OptionType::Put, scheme,
            log_price_steps, time_steps,
            ExerciseStyle::American);

        EXPECT_NEAR(result.price, reference, 0.20)
            << "Scheme: " << static_cast<int>(scheme);
    }
}

TEST(FiniteDifferenceTest, AmericanCallMatchesEuropeanCall)
{
    constexpr std::array<FiniteDifferenceScheme, 3> schemes = {
        FiniteDifferenceScheme::ExplicitEuler,
        FiniteDifferenceScheme::ImplicitEuler,
        FiniteDifferenceScheme::CrankNicolson
    };

    const double reference = quant::black_scholes_call(
        spot, strike, rate, volatility, maturity);

    for (const auto scheme : schemes) {
        const auto result = quant::finite_difference_price(
            spot, strike, rate, volatility, maturity,
            OptionType::Call, scheme,
            log_price_steps, time_steps,
            ExerciseStyle::American);

        EXPECT_NEAR(result.price, reference, 0.20)
            << "Scheme: " << static_cast<int>(scheme);
    }
}

TEST(FiniteDifferenceTest, AmericanPutIsNotCheaperThanEuropeanPut)
{
    constexpr std::array<FiniteDifferenceScheme, 3> schemes = {
        FiniteDifferenceScheme::ExplicitEuler,
        FiniteDifferenceScheme::ImplicitEuler,
        FiniteDifferenceScheme::CrankNicolson
    };

    for (const auto scheme : schemes) {
        const auto european = quant::finite_difference_price(
            spot, strike, rate, volatility, maturity,
            OptionType::Put, scheme,
            log_price_steps, time_steps);

        const auto american = quant::finite_difference_price(
            spot, strike, rate, volatility, maturity,
            OptionType::Put, scheme,
            log_price_steps, time_steps,
            ExerciseStyle::American);

        EXPECT_GE(american.price, european.price - 1e-8)
            << "Scheme: " << static_cast<int>(scheme);
    }
}

} // namespace
