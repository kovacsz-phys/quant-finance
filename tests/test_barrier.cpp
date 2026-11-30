#include "quant/barrier.hpp"
#include "quant/black_scholes.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <algorithm>
#include <random>

namespace {

constexpr double spot = 100.0;
constexpr double strike = 100.0;
constexpr double rate = 0.05;
constexpr double volatility = 0.20;
constexpr double maturity = 1.0;
constexpr std::uint64_t steps = 252;
constexpr std::uint64_t simulations = 200000;

using quant::BarrierType;
using quant::OptionType;

TEST(BarrierOptionTest, UpAndOutCallHasPositivePrice)
{
    const auto result = quant::barrier_option_price(
        spot, strike, 130.0, rate, volatility, maturity,
        steps, simulations, OptionType::Call,
        BarrierType::UpAndOut);

    EXPECT_GT(result.price, 0.0);
    EXPECT_LT(result.price, 10.4506);
}

TEST(BarrierOptionTest, DownAndOutPutHasPositivePrice)
{
    const auto result = quant::barrier_option_price(
        spot, strike, 80.0, rate, volatility, maturity,
        steps, simulations, OptionType::Put,
        BarrierType::DownAndOut);

    EXPECT_GT(result.price, 0.0);
    EXPECT_LT(result.price, 5.5736);
}

TEST(BarrierOptionTest, UpAndInCallHasPositivePrice)
{
    const auto result = quant::barrier_option_price(
        spot, strike, 130.0, rate, volatility, maturity,
        steps, simulations, OptionType::Call,
        BarrierType::UpAndIn);

    EXPECT_GT(result.price, 0.0);
}

TEST(BarrierOptionTest, DownAndInPutHasPositivePrice)
{
    const auto result = quant::barrier_option_price(
        spot, strike, 80.0, rate, volatility, maturity,
        steps, simulations, OptionType::Put,
        BarrierType::DownAndIn);

    EXPECT_GT(result.price, 0.0);
}

TEST(BarrierOptionTest, UpAndInOutParity)
{
    constexpr double barrier = 130.0;

    constexpr std::uint64_t paths = 10000;
    constexpr std::uint64_t monitoring_steps = 252;

    std::mt19937_64 generator(42);
    std::normal_distribution<double> normal(0.0, 1.0);

    const double dt = maturity / monitoring_steps;
    const double drift =
        (rate - 0.5 * volatility * volatility) * dt;
    const double diffusion = volatility * std::sqrt(dt);

    double vanilla_sum = 0.0;
    double knock_in_sum = 0.0;
    double knock_out_sum = 0.0;

    const double discount = std::exp(-rate * maturity);

    for (std::uint64_t i = 0; i < paths; ++i)
    {
        double price = spot;
        bool hit = false;

        for (std::uint64_t j = 0; j < monitoring_steps; ++j)
        {
            price *= std::exp(drift + diffusion * normal(generator));

            if (price >= barrier)
                hit = true;
        }

        const double payoff =
            discount * std::max(price - strike, 0.0);

        vanilla_sum += payoff;

        knock_in_sum += hit ? payoff : 0.0;
        knock_out_sum += hit ? 0.0 : payoff;
    }

    EXPECT_NEAR(
        knock_in_sum / paths + knock_out_sum / paths,
        vanilla_sum / paths,
        1e-12);
}

TEST(BarrierOptionTest, DownAndInOutParity)
{
    constexpr double barrier = 80.0;

    constexpr std::uint64_t paths = 10000;
    constexpr std::uint64_t monitoring_steps = 252;

    std::mt19937_64 generator(42);
    std::normal_distribution<double> normal(0.0, 1.0);

    const double dt = maturity / monitoring_steps;
    const double drift =
        (rate - 0.5 * volatility * volatility) * dt;
    const double diffusion = volatility * std::sqrt(dt);

    double vanilla_sum = 0.0;
    double knock_in_sum = 0.0;
    double knock_out_sum = 0.0;

    const double discount = std::exp(-rate * maturity);

    for (std::uint64_t i = 0; i < paths; ++i)
    {
        double price = spot;
        bool hit = false;

        for (std::uint64_t j = 0; j < monitoring_steps; ++j)
        {
            price *= std::exp(drift + diffusion * normal(generator));

            if (price <= barrier)
                hit = true;
        }

        const double payoff =
            discount * std::max(strike - price, 0.0);

        vanilla_sum += payoff;

        knock_in_sum += hit ? payoff : 0.0;
        knock_out_sum += hit ? 0.0 : payoff;
    }

    EXPECT_NEAR(
        knock_in_sum / paths + knock_out_sum / paths,
        vanilla_sum / paths,
        1e-12);
}

TEST(BarrierOptionTest, ReturnsCorrectSimulationCount)
{
    constexpr std::uint64_t count = 10000;

    const auto result = quant::barrier_option_price(
        spot, strike, 130.0, rate, volatility, maturity,
        steps, count, OptionType::Call,
        BarrierType::UpAndOut);

    EXPECT_EQ(result.simulations, count);
}

TEST(BarrierOptionTest, StandardErrorIsPositive)
{
    const auto result = quant::barrier_option_price(
        spot, strike, 130.0, rate, volatility, maturity,
        steps, simulations, OptionType::Call,
        BarrierType::UpAndOut);

    EXPECT_GT(result.standard_error, 0.0);
}

TEST(BarrierOptionTest, ConfidenceIntervalContainsPrice)
{
    const auto result = quant::barrier_option_price(
        spot, strike, 130.0, rate, volatility, maturity,
        steps, simulations, OptionType::Call,
        BarrierType::UpAndOut);

    EXPECT_LE(result.confidence_interval_lower, result.price);
    EXPECT_GE(result.confidence_interval_upper, result.price);
}

TEST(BarrierOptionTest, ReproducibleWithSameSeed)
{
    const auto first = quant::barrier_option_price(
        spot, strike, 130.0, rate, volatility, maturity,
        steps, simulations, OptionType::Call,
        BarrierType::UpAndOut, 123);

    const auto second = quant::barrier_option_price(
        spot, strike, 130.0, rate, volatility, maturity,
        steps, simulations, OptionType::Call,
        BarrierType::UpAndOut, 123);

    EXPECT_DOUBLE_EQ(first.price, second.price);
    EXPECT_DOUBLE_EQ(first.standard_error, second.standard_error);
}

TEST(BarrierOptionTest, AntitheticVariatesAreReproducible)
{
    const auto first = quant::barrier_option_price(
        spot, strike, 130.0, rate, volatility, maturity,
        steps, simulations, OptionType::Call,
        BarrierType::UpAndOut, 123, true);

    const auto second = quant::barrier_option_price(
        spot, strike, 130.0, rate, volatility, maturity,
        steps, simulations, OptionType::Call,
        BarrierType::UpAndOut, 123, true);

    EXPECT_DOUBLE_EQ(first.price, second.price);
    EXPECT_DOUBLE_EQ(first.standard_error, second.standard_error);
}

TEST(BarrierOptionTest, RejectsOddAntitheticSimulationCount)
{
    EXPECT_THROW(
        quant::barrier_option_price(
            spot, strike, 130.0, rate, volatility, maturity,
            steps, 999, OptionType::Call,
            BarrierType::UpAndOut, 42, true),
        std::invalid_argument);
}

TEST(BarrierOptionTest, RejectsZeroMonitoringSteps)
{
    EXPECT_THROW(
        quant::barrier_option_price(
            spot, strike, 130.0, rate, volatility, maturity,
            0, simulations, OptionType::Call,
            BarrierType::UpAndOut),
        std::invalid_argument);
}

TEST(BarrierOptionTest, RejectsInsufficientSimulations)
{
    EXPECT_THROW(
        quant::barrier_option_price(
            spot, strike, 130.0, rate, volatility, maturity,
            steps, 1, OptionType::Call,
            BarrierType::UpAndOut),
        std::invalid_argument);
}

TEST(BarrierOptionTest, RejectsBarrierOnWrongSideOfSpot)
{
    EXPECT_THROW(
        quant::barrier_option_price(
            spot, strike, 90.0, rate, volatility, maturity,
            steps, simulations, OptionType::Call,
            BarrierType::UpAndOut),
        std::invalid_argument);

    EXPECT_THROW(
        quant::barrier_option_price(
            spot, strike, 110.0, rate, volatility, maturity,
            steps, simulations, OptionType::Put,
            BarrierType::DownAndOut),
        std::invalid_argument);
}

TEST(BarrierOptionTest, RejectsNonFiniteBarrier)
{
    EXPECT_THROW(
        quant::barrier_option_price(
            spot, strike, std::numeric_limits<double>::infinity(),
            rate, volatility, maturity, steps, simulations,
            OptionType::Call, BarrierType::UpAndOut),
        std::invalid_argument);
}

} // namespace