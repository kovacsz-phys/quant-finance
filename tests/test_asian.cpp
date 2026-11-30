#include "quant/asian.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace {

constexpr double SPOT = 100.0;
constexpr double STRIKE = 100.0;
constexpr double RATE = 0.05;
constexpr double VOLATILITY = 0.20;
constexpr double MATURITY = 1.0;

constexpr std::uint64_t STEPS = 252;
constexpr std::uint64_t SIMULATIONS = 100000;

TEST(AsianOptionTest, CallPriceIsPositive)
{
    const auto result = quant::asian_option_price(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call);

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.price));
}

TEST(AsianOptionTest, PutPriceIsPositive)
{
    const auto result = quant::asian_option_price(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Put);

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.price));
}

TEST(AsianOptionTest, StandardErrorIsPositive)
{
    const auto result = quant::asian_option_price(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call);

    EXPECT_GT(result.standard_error, 0.0);
}

TEST(AsianOptionTest, ConfidenceIntervalContainsEstimate)
{
    const auto result = quant::asian_option_price(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call);

    EXPECT_LE(result.confidence_interval_lower, result.price);
    EXPECT_GE(result.confidence_interval_upper, result.price);
}

TEST(AsianOptionTest, ReturnsSimulationCount)
{
    const auto result = quant::asian_option_price(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call);

    EXPECT_EQ(result.simulations, SIMULATIONS);
}

TEST(AsianOptionTest, ReproducibleWithSameSeed)
{
    const auto first = quant::asian_option_price(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call, 123);

    const auto second = quant::asian_option_price(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call, 123);

    EXPECT_DOUBLE_EQ(first.price, second.price);
    EXPECT_DOUBLE_EQ(first.standard_error, second.standard_error);
}

TEST(AsianOptionTest, AntitheticVariatesAreReproducible)
{
    const auto first = quant::asian_option_price(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call, 123, true);

    const auto second = quant::asian_option_price(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call, 123, true);

    EXPECT_DOUBLE_EQ(first.price, second.price);
    EXPECT_DOUBLE_EQ(first.standard_error, second.standard_error);
}

TEST(AsianOptionTest, AntitheticCallHasPositivePrice)
{
    const auto result = quant::asian_option_price(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call, 42, true);

    EXPECT_GT(result.price, 0.0);
    EXPECT_GT(result.standard_error, 0.0);
}

TEST(AsianOptionTest, RejectsOddAntitheticSimulationCount)
{
    EXPECT_THROW(
        quant::asian_option_price(
            SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
            STEPS, 999, quant::OptionType::Call, 42, true),
        std::invalid_argument);
}

TEST(AsianOptionTest, RejectsZeroMonitoringSteps)
{
    EXPECT_THROW(
        quant::asian_option_price(
            SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
            0, SIMULATIONS, quant::OptionType::Call),
        std::invalid_argument);
}

TEST(AsianOptionTest, RejectsInsufficientSimulations)
{
    EXPECT_THROW(
        quant::asian_option_price(
            SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
            STEPS, 1, quant::OptionType::Call),
        std::invalid_argument);
}

TEST(AsianOptionTest, RejectsInvalidSpot)
{
    EXPECT_THROW(
        quant::asian_option_price(
            0.0, STRIKE, RATE, VOLATILITY, MATURITY,
            STEPS, SIMULATIONS, quant::OptionType::Call),
        std::invalid_argument);
}

TEST(AsianOptionTest, RejectsInvalidVolatility)
{
    EXPECT_THROW(
        quant::asian_option_price(
            SPOT, STRIKE, RATE, 0.0, MATURITY,
            STEPS, SIMULATIONS, quant::OptionType::Call),
        std::invalid_argument);
}

TEST(AsianOptionTest, RejectsNonFiniteInput)
{
    EXPECT_THROW(
        quant::asian_option_price(
            SPOT, STRIKE, RATE,
            std::numeric_limits<double>::infinity(),
            MATURITY, STEPS, SIMULATIONS,
            quant::OptionType::Call),
        std::invalid_argument);
}

TEST(GeometricAsianTest, OneMonitoringDateMatchesBlackScholesCall)
{
    const double price = quant::geometric_asian_option_price(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        1, quant::OptionType::Call);

    EXPECT_NEAR(price, 10.450583572185565, 1e-8);
}

TEST(GeometricAsianTest, OneMonitoringDateMatchesBlackScholesPut)
{
    const double price = quant::geometric_asian_option_price(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        1, quant::OptionType::Put);

    EXPECT_NEAR(price, 5.573526022256971, 1e-8);
}

TEST(GeometricAsianTest, PutCallParity)
{
    constexpr double n = static_cast<double>(STEPS);

    const double expected_geometric_average =
        SPOT * std::exp(
            (RATE - 0.5 * VOLATILITY * VOLATILITY) *
            MATURITY * (n + 1.0) / (2.0 * n) +
            0.5 * VOLATILITY * VOLATILITY * MATURITY *
            (n + 1.0) * (2.0 * n + 1.0) /
            (6.0 * n * n));

    const double call = quant::geometric_asian_option_price(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, quant::OptionType::Call);

    const double put = quant::geometric_asian_option_price(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, quant::OptionType::Put);

    const double expected_difference =
        std::exp(-RATE * MATURITY) *
        (expected_geometric_average - STRIKE);

    EXPECT_NEAR(call - put, expected_difference, 1e-10);
}

TEST(GeometricAsianTest, RejectsZeroMonitoringSteps)
{
    EXPECT_THROW(
        quant::geometric_asian_option_price(
            SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
            0, quant::OptionType::Call),
        std::invalid_argument);
}

TEST(GeometricAsianTest, RejectsInvalidSpot)
{
    EXPECT_THROW(
        quant::geometric_asian_option_price(
            0.0, STRIKE, RATE, VOLATILITY, MATURITY,
            STEPS, quant::OptionType::Call),
        std::invalid_argument);
}

TEST(GeometricAsianTest, RejectsInvalidVolatility)
{
    EXPECT_THROW(
        quant::geometric_asian_option_price(
            SPOT, STRIKE, RATE, 0.0, MATURITY,
            STEPS, quant::OptionType::Call),
        std::invalid_argument);
}

TEST(AsianControlVariateTest, CallPriceIsPositive)
{
    const auto result = quant::asian_option_price_control_variate(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call);

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.price));
}

TEST(AsianControlVariateTest, PutPriceIsPositive)
{
    const auto result = quant::asian_option_price_control_variate(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Put);

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.price));
}

TEST(AsianControlVariateTest, StandardErrorIsPositive)
{
    const auto result = quant::asian_option_price_control_variate(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call);

    EXPECT_GT(result.standard_error, 0.0);
}

TEST(AsianControlVariateTest, CoefficientIsPositive)
{
    const auto result = quant::asian_option_price_control_variate(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call);

    EXPECT_GT(result.control_variate_coefficient, 0.0);
}

TEST(AsianControlVariateTest, ConfidenceIntervalContainsEstimate)
{
    const auto result = quant::asian_option_price_control_variate(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call);

    EXPECT_LE(result.confidence_interval_lower, result.price);
    EXPECT_GE(result.confidence_interval_upper, result.price);
}

TEST(AsianControlVariateTest, ReturnsSimulationCount)
{
    const auto result = quant::asian_option_price_control_variate(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call);

    EXPECT_EQ(result.simulations, SIMULATIONS);
}

TEST(AsianControlVariateTest, ReproducibleWithSameSeed)
{
    const auto first = quant::asian_option_price_control_variate(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call, 123);

    const auto second = quant::asian_option_price_control_variate(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call, 123);

    EXPECT_DOUBLE_EQ(first.price, second.price);
    EXPECT_DOUBLE_EQ(first.standard_error, second.standard_error);
    EXPECT_DOUBLE_EQ(
        first.control_variate_coefficient,
        second.control_variate_coefficient);
}

TEST(AsianControlVariateTest, AntitheticVariatesAreReproducible)
{
    const auto first = quant::asian_option_price_control_variate(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call, 123, true);

    const auto second = quant::asian_option_price_control_variate(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call, 123, true);

    EXPECT_DOUBLE_EQ(first.price, second.price);
    EXPECT_DOUBLE_EQ(first.standard_error, second.standard_error);
}

TEST(AsianControlVariateTest, AntitheticCallHasPositivePrice)
{
    const auto result = quant::asian_option_price_control_variate(
        SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
        STEPS, SIMULATIONS, quant::OptionType::Call, 42, true);

    EXPECT_GT(result.price, 0.0);
    EXPECT_GT(result.standard_error, 0.0);
}

TEST(AsianControlVariateTest, RejectsOddAntitheticSimulationCount)
{
    EXPECT_THROW(
        quant::asian_option_price_control_variate(
            SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
            STEPS, 999, quant::OptionType::Call, 42, true),
        std::invalid_argument);
}

TEST(AsianControlVariateTest, RejectsInsufficientSimulations)
{
    EXPECT_THROW(
        quant::asian_option_price_control_variate(
            SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
            STEPS, 1, quant::OptionType::Call),
        std::invalid_argument);
}

TEST(AsianControlVariateTest, RejectsZeroMonitoringSteps)
{
    EXPECT_THROW(
        quant::asian_option_price_control_variate(
            SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
            0, SIMULATIONS, quant::OptionType::Call),
        std::invalid_argument);
}

TEST(AsianControlVariateTest, RejectsInvalidSpot)
{
    EXPECT_THROW(
        quant::asian_option_price_control_variate(
            0.0, STRIKE, RATE, VOLATILITY, MATURITY,
            STEPS, SIMULATIONS, quant::OptionType::Call),
        std::invalid_argument);
}

TEST(AsianControlVariateTest, RejectsInvalidVolatility)
{
    EXPECT_THROW(
        quant::asian_option_price_control_variate(
            SPOT, STRIKE, RATE, 0.0, MATURITY,
            STEPS, SIMULATIONS, quant::OptionType::Call),
        std::invalid_argument);
}

} // namespace