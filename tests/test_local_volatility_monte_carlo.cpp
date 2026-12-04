#include "quant/local_volatility_monte_carlo.hpp"
#include "quant/black_scholes.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {

using quant::ImpliedVolatilitySurface;
using quant::LocalVolatilitySurface;
using quant::MonteCarloResult;
using quant::OptionType;

constexpr double SPOT = 100.0;
constexpr double STRIKE = 100.0;
constexpr double RATE = 0.05;
constexpr double DIVIDEND_YIELD = 0.0;
constexpr double VOLATILITY = 0.20;
constexpr double MATURITY = 1.0;

LocalVolatilitySurface make_constant_local_surface()
{
    std::vector<double> strikes;
    std::vector<double> maturities;

    for (int k = 60; k <= 140; k += 2)
        strikes.push_back(static_cast<double>(k));

    for (int i = 0; i <= 38; ++i)
        maturities.push_back(0.1 + 0.05 * i);

    std::vector<std::vector<double>> volatilities(
        maturities.size(),
        std::vector<double>(strikes.size(), VOLATILITY));

    ImpliedVolatilitySurface implied_surface(
        strikes, maturities, volatilities);

    return LocalVolatilitySurface(
        implied_surface, SPOT, RATE, DIVIDEND_YIELD);
}

} // namespace

TEST(LocalVolatilityMonteCarloTest, RecoversBlackScholesCallPrice)
{
    const auto surface = make_constant_local_surface();

    constexpr std::uint64_t SIMULATIONS = 200000;

    const MonteCarloResult result =
        quant::local_volatility_monte_carlo_price(
            SPOT,
            STRIKE,
            RATE,
            DIVIDEND_YIELD,
            MATURITY,
            SIMULATIONS,
            OptionType::Call,
            surface,
            100,
            42);

    const double reference =
        quant::black_scholes_call(
            SPOT, STRIKE, RATE, VOLATILITY, MATURITY);

    EXPECT_NEAR(result.price, reference, 0.15);
    EXPECT_GT(result.standard_error, 0.0);
    EXPECT_EQ(result.simulations, SIMULATIONS);
}

TEST(LocalVolatilityMonteCarloTest, RecoversBlackScholesPutPrice)
{
    const auto surface = make_constant_local_surface();

    const MonteCarloResult result =
        quant::local_volatility_monte_carlo_price(
            SPOT,
            STRIKE,
            RATE,
            DIVIDEND_YIELD,
            MATURITY,
            200000,
            OptionType::Put,
            surface,
            100,
            42);

    const double reference =
        quant::black_scholes_put(
            SPOT, STRIKE, RATE, VOLATILITY, MATURITY);

    EXPECT_NEAR(result.price, reference, 0.15);
}

TEST(LocalVolatilityMonteCarloTest, ReproducesResultsWithSameSeed)
{
    const auto surface = make_constant_local_surface();

    const auto first =
        quant::local_volatility_monte_carlo_price(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, 10000, OptionType::Call,
            surface, 50, 12345);

    const auto second =
        quant::local_volatility_monte_carlo_price(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, 10000, OptionType::Call,
            surface, 50, 12345);

    EXPECT_DOUBLE_EQ(first.price, second.price);
    EXPECT_DOUBLE_EQ(first.standard_error, second.standard_error);
}

TEST(LocalVolatilityMonteCarloTest, SupportsAntitheticVariates)
{
    const auto surface = make_constant_local_surface();

    const auto result =
        quant::local_volatility_monte_carlo_price(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, 10000, OptionType::Call,
            surface, 50, 42, true);

    EXPECT_TRUE(std::isfinite(result.price));
    EXPECT_GT(result.standard_error, 0.0);
    EXPECT_EQ(result.simulations, 10000);
}

TEST(LocalVolatilityMonteCarloTest, ProducesValidConfidenceInterval)
{
    const auto surface = make_constant_local_surface();

    const auto result =
        quant::local_volatility_monte_carlo_price(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, 10000, OptionType::Call,
            surface, 50, 42);

    EXPECT_LT(result.confidence_interval_lower, result.price);
    EXPECT_GT(result.confidence_interval_upper, result.price);
}

TEST(LocalVolatilityMonteCarloTest, RejectsInvalidSpot)
{
    const auto surface = make_constant_local_surface();

    EXPECT_THROW(
        quant::local_volatility_monte_carlo_price(
            0.0, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, 1000, OptionType::Call,
            surface, 50),
        std::invalid_argument);
}

TEST(LocalVolatilityMonteCarloTest, RejectsInvalidStrike)
{
    const auto surface = make_constant_local_surface();

    EXPECT_THROW(
        quant::local_volatility_monte_carlo_price(
            SPOT, -1.0, RATE, DIVIDEND_YIELD,
            MATURITY, 1000, OptionType::Call,
            surface, 50),
        std::invalid_argument);
}

TEST(LocalVolatilityMonteCarloTest, RejectsInvalidMaturity)
{
    const auto surface = make_constant_local_surface();

    EXPECT_THROW(
        quant::local_volatility_monte_carlo_price(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            0.0, 1000, OptionType::Call,
            surface, 50),
        std::invalid_argument);
}

TEST(LocalVolatilityMonteCarloTest, RejectsInsufficientSimulations)
{
    const auto surface = make_constant_local_surface();

    EXPECT_THROW(
        quant::local_volatility_monte_carlo_price(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, 1, OptionType::Call,
            surface, 50),
        std::invalid_argument);
}

TEST(LocalVolatilityMonteCarloTest, RejectsInvalidTimeSteps)
{
    const auto surface = make_constant_local_surface();

    EXPECT_THROW(
        quant::local_volatility_monte_carlo_price(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, 1000, OptionType::Call,
            surface, 0),
        std::invalid_argument);
}

TEST(LocalVolatilityMonteCarloTest, RejectsOddAntitheticSimulationCount)
{
    const auto surface = make_constant_local_surface();

    EXPECT_THROW(
        quant::local_volatility_monte_carlo_price(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, 999, OptionType::Call,
            surface, 50, 42, true),
        std::invalid_argument);
}