#include "quant/heston_monte_carlo.hpp"
#include "quant/black_scholes.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace {

constexpr double SPOT = 100.0;
constexpr double STRIKE = 100.0;
constexpr double RATE = 0.05;
constexpr double DIVIDEND_YIELD = 0.02;
constexpr double MATURITY = 1.0;
constexpr std::uint64_t SIMULATIONS = 100000;
constexpr std::size_t STEPS = 252;

const quant::HestonParameters PARAMETERS{
    0.04, 2.0, 0.04, 0.30, -0.70
};

TEST(HestonMonteCarloTest, ReturnsPositiveCallPrice)
{
    const auto result = quant::heston_monte_carlo_price(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, SIMULATIONS, STEPS,
        quant::OptionType::Call, PARAMETERS);

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.price));
}

TEST(HestonMonteCarloTest, ReturnsPositivePutPrice)
{
    const auto result = quant::heston_monte_carlo_price(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, SIMULATIONS, STEPS,
        quant::OptionType::Put, PARAMETERS);

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.price));
}

TEST(HestonMonteCarloTest, ReturnsCorrectSimulationCount)
{
    const auto result = quant::heston_monte_carlo_price(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, 1000, STEPS,
        quant::OptionType::Call, PARAMETERS);

    EXPECT_EQ(result.simulations, 1000);
}

TEST(HestonMonteCarloTest, ReturnsValidConfidenceInterval)
{
    const auto result = quant::heston_monte_carlo_price(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, SIMULATIONS, STEPS,
        quant::OptionType::Call, PARAMETERS);

    EXPECT_GE(result.standard_error, 0.0);
    EXPECT_LT(result.confidence_interval_lower, result.price);
    EXPECT_GT(result.confidence_interval_upper, result.price);
}

TEST(HestonMonteCarloTest, ReproducibleWithSameSeed)
{
    const auto result1 = quant::heston_monte_carlo_price(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, 10000, STEPS,
        quant::OptionType::Call, PARAMETERS, 12345);

    const auto result2 = quant::heston_monte_carlo_price(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, 10000, STEPS,
        quant::OptionType::Call, PARAMETERS, 12345);

    EXPECT_DOUBLE_EQ(result1.price, result2.price);
    EXPECT_DOUBLE_EQ(result1.standard_error, result2.standard_error);
}

TEST(HestonMonteCarloTest, DifferentSeedsProduceDifferentPrices)
{
    const auto result1 = quant::heston_monte_carlo_price(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, 10000, STEPS,
        quant::OptionType::Call, PARAMETERS, 12345);

    const auto result2 = quant::heston_monte_carlo_price(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, 10000, STEPS,
        quant::OptionType::Call, PARAMETERS, 54321);

    EXPECT_NE(result1.price, result2.price);
}

TEST(HestonMonteCarloTest, SupportsAntitheticVariates)
{
    const auto result = quant::heston_monte_carlo_price(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, 10000, STEPS,
        quant::OptionType::Call, PARAMETERS, 42, true);

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.standard_error));
    EXPECT_EQ(result.simulations, 10000);
}

TEST(HestonMonteCarloTest, AcceptsNegativeInterestRate)
{
    const auto result = quant::heston_monte_carlo_price(
        SPOT, STRIKE, -0.02, DIVIDEND_YIELD,
        MATURITY, 1000, STEPS,
        quant::OptionType::Call, PARAMETERS);

    EXPECT_TRUE(std::isfinite(result.price));
}

TEST(HestonMonteCarloTest, AcceptsZeroDividendYield)
{
    const auto result = quant::heston_monte_carlo_price(
        SPOT, STRIKE, RATE, 0.0,
        MATURITY, 1000, STEPS,
        quant::OptionType::Call, PARAMETERS);

    EXPECT_TRUE(std::isfinite(result.price));
}

TEST(HestonMonteCarloTest, ConstantVarianceApproachesBlackScholes)
{
    auto parameters = PARAMETERS;
    parameters.initial_variance = 0.04;
    parameters.long_run_variance = 0.04;
    parameters.volatility_of_variance = 0.0;

    const auto heston = quant::heston_monte_carlo_price(
        SPOT, STRIKE, RATE, 0.0,
        MATURITY, 300000, 1,
        quant::OptionType::Call, parameters, 12345);

    const double black_scholes =
        quant::black_scholes_call(
            SPOT, STRIKE, RATE, 0.20, MATURITY);

    EXPECT_NEAR(heston.price, black_scholes, 0.12);
}

TEST(HestonMonteCarloTest, RejectsInvalidSpot)
{
    EXPECT_THROW(
        quant::heston_monte_carlo_price(
            0.0, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, 1000, STEPS,
            quant::OptionType::Call, PARAMETERS),
        std::invalid_argument);
}

TEST(HestonMonteCarloTest, RejectsInvalidStrike)
{
    EXPECT_THROW(
        quant::heston_monte_carlo_price(
            SPOT, 0.0, RATE, DIVIDEND_YIELD,
            MATURITY, 1000, STEPS,
            quant::OptionType::Call, PARAMETERS),
        std::invalid_argument);
}

TEST(HestonMonteCarloTest, RejectsInvalidMaturity)
{
    EXPECT_THROW(
        quant::heston_monte_carlo_price(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            0.0, 1000, STEPS,
            quant::OptionType::Call, PARAMETERS),
        std::invalid_argument);
}

TEST(HestonMonteCarloTest, RejectsInsufficientSimulations)
{
    EXPECT_THROW(
        quant::heston_monte_carlo_price(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, 1, STEPS,
            quant::OptionType::Call, PARAMETERS),
        std::invalid_argument);
}

TEST(HestonMonteCarloTest, RejectsZeroSteps)
{
    EXPECT_THROW(
        quant::heston_monte_carlo_price(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, 1000, 0,
            quant::OptionType::Call, PARAMETERS),
        std::invalid_argument);
}

TEST(HestonMonteCarloTest, RejectsOddAntitheticSimulationCount)
{
    EXPECT_THROW(
        quant::heston_monte_carlo_price(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, 999, STEPS,
            quant::OptionType::Call, PARAMETERS, 42, true),
        std::invalid_argument);
}

TEST(HestonMonteCarloTest, RejectsInsufficientAntitheticSimulations)
{
    EXPECT_THROW(
        quant::heston_monte_carlo_price(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, 2, STEPS,
            quant::OptionType::Call, PARAMETERS, 42, true),
        std::invalid_argument);
}

TEST(HestonMonteCarloTest, RejectsInvalidInitialVariance)
{
    auto parameters = PARAMETERS;
    parameters.initial_variance = -0.01;

    EXPECT_THROW(
        quant::heston_monte_carlo_price(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, 1000, STEPS,
            quant::OptionType::Call, parameters),
        std::invalid_argument);
}

TEST(HestonMonteCarloTest, RejectsInvalidCorrelation)
{
    auto parameters = PARAMETERS;
    parameters.correlation = 1.1;

    EXPECT_THROW(
        quant::heston_monte_carlo_price(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, 1000, STEPS,
            quant::OptionType::Call, parameters),
        std::invalid_argument);
}

TEST(HestonMonteCarloTest, RejectsNonFiniteInputs)
{
    EXPECT_THROW(
        quant::heston_monte_carlo_price(
            std::numeric_limits<double>::quiet_NaN(),
            STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, 1000, STEPS,
            quant::OptionType::Call, PARAMETERS),
        std::invalid_argument);
}

TEST(HestonMonteCarloTest, SatisfiesPutCallParity)
{
    const auto call = quant::heston_monte_carlo_price(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, SIMULATIONS, STEPS,
        quant::OptionType::Call, PARAMETERS, 12345, true);

    const auto put = quant::heston_monte_carlo_price(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, SIMULATIONS, STEPS,
        quant::OptionType::Put, PARAMETERS, 12345, true);

    const double expected_parity =
        SPOT * std::exp(-DIVIDEND_YIELD * MATURITY)
        - STRIKE * std::exp(-RATE * MATURITY);

    EXPECT_NEAR(
        call.price - put.price,
        expected_parity,
        0.30);
}

} // namespace
