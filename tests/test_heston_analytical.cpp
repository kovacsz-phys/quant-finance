#include "quant/heston_analytical.hpp"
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

const quant::HestonParameters PARAMETERS{
    0.04, 2.0, 0.04, 0.30, -0.70
};

TEST(HestonAnalyticalTest, ReturnsPositiveCallPrice)
{
    const double price = quant::heston_european_call(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, PARAMETERS);

    EXPECT_GT(price, 0.0);
    EXPECT_TRUE(std::isfinite(price));
}

TEST(HestonAnalyticalTest, ReturnsPositivePutPrice)
{
    const double price = quant::heston_european_put(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, PARAMETERS);

    EXPECT_GT(price, 0.0);
    EXPECT_TRUE(std::isfinite(price));
}

TEST(HestonAnalyticalTest, SatisfiesPutCallParity)
{
    const double call = quant::heston_european_call(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, PARAMETERS);

    const double put = quant::heston_european_put(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, PARAMETERS);

    const double expected =
        SPOT * std::exp(-DIVIDEND_YIELD * MATURITY) -
        STRIKE * std::exp(-RATE * MATURITY);

    EXPECT_NEAR(call - put, expected, 1.0e-10);
}

TEST(HestonAnalyticalTest, ConstantVarianceMatchesBlackScholes)
{
    auto parameters = PARAMETERS;
    parameters.initial_variance = 0.04;
    parameters.long_run_variance = 0.04;
    parameters.volatility_of_variance = 0.0;

    const double heston = quant::heston_european_call(
        SPOT, STRIKE, RATE, 0.0,
        MATURITY, parameters);

    const double black_scholes = quant::black_scholes_call(
        SPOT, STRIKE, RATE, 0.20, MATURITY);

    EXPECT_NEAR(heston, black_scholes, 1.0e-10);
}

TEST(HestonAnalyticalTest, AgreesWithMonteCarlo)
{
    constexpr std::uint64_t SIMULATIONS = 200000;
    constexpr std::size_t MC_STEPS = 252;

    const double analytical = quant::heston_european_call(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, PARAMETERS);

    const auto monte_carlo = quant::heston_monte_carlo_price(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, SIMULATIONS, MC_STEPS,
        quant::OptionType::Call, PARAMETERS, 12345, true);

    EXPECT_NEAR(
        monte_carlo.price,
        analytical,
        4.0 * monte_carlo.standard_error + 0.10);
}

TEST(HestonAnalyticalTest, IntegrationResolutionIsStable)
{
    const double coarse = quant::heston_european_call(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, PARAMETERS, 5000, 200.0);

    const double fine = quant::heston_european_call(
        SPOT, STRIKE, RATE, DIVIDEND_YIELD,
        MATURITY, PARAMETERS, 10000, 200.0);

    EXPECT_NEAR(coarse, fine, 1.0e-4);
}

TEST(HestonAnalyticalTest, RejectsInvalidSpot)
{
    EXPECT_THROW(
        quant::heston_european_call(
            0.0, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, PARAMETERS),
        std::invalid_argument);
}

TEST(HestonAnalyticalTest, RejectsInvalidStrike)
{
    EXPECT_THROW(
        quant::heston_european_call(
            SPOT, 0.0, RATE, DIVIDEND_YIELD,
            MATURITY, PARAMETERS),
        std::invalid_argument);
}

TEST(HestonAnalyticalTest, RejectsInvalidMaturity)
{
    EXPECT_THROW(
        quant::heston_european_call(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            0.0, PARAMETERS),
        std::invalid_argument);
}

TEST(HestonAnalyticalTest, RejectsInvalidIntegrationSteps)
{
    EXPECT_THROW(
        quant::heston_european_call(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, PARAMETERS, 9999),
        std::invalid_argument);
}

TEST(HestonAnalyticalTest, RejectsInvalidIntegrationUpperBound)
{
    EXPECT_THROW(
        quant::heston_european_call(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, PARAMETERS, 10000, 0.0),
        std::invalid_argument);
}

TEST(HestonAnalyticalTest, RejectsInvalidCorrelation)
{
    auto parameters = PARAMETERS;
    parameters.correlation = 1.1;

    EXPECT_THROW(
        quant::heston_european_call(
            SPOT, STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, parameters),
        std::invalid_argument);
}

TEST(HestonAnalyticalTest, RejectsNonFiniteInputs)
{
    EXPECT_THROW(
        quant::heston_european_call(
            std::numeric_limits<double>::quiet_NaN(),
            STRIKE, RATE, DIVIDEND_YIELD,
            MATURITY, PARAMETERS),
        std::invalid_argument);
}


TEST(HestonAnalyticalTest, HandlesNegativeBAtFirstMomentArgument)
{
    // Regression case from the Heston Sobol dataset benchmark.
    // The Feller condition is violated, but the parameters are valid.
    const quant::HestonParameters parameters{
        0.1490247731,
        0.3573819963,
        0.0124443840,
        0.7059424718,
        0.6875337657
    };

    const double spot = std::exp(0.2978584372);
    const double rate = 0.0919005646;
    const double dividend = 0.0776855819;
    const double maturity = 0.0915762272;

    const double price = quant::heston_european_call(
        spot,
        1.0,
        rate,
        dividend,
        maturity,
        parameters,
        10000,
        200.0
    );

    EXPECT_TRUE(std::isfinite(price));
    EXPECT_GE(price, 0.0);
    EXPECT_LE(
        price,
        spot * std::exp(-dividend * maturity)
    );
}

} // namespace