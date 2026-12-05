#include "quant/heston.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace {

constexpr double SPOT = 100.0;
constexpr double RATE = 0.05;
constexpr double DIVIDEND_YIELD = 0.02;
constexpr double MATURITY = 1.0;
constexpr std::size_t STEPS = 252;

const quant::HestonParameters PARAMETERS{
    0.04,  // Initial variance
    2.0,   // Mean reversion rate
    0.04,  // Long-run variance
    0.30,  // Volatility of variance
    -0.70  // Correlation
};

TEST(HestonTest, ReturnsCorrectPathLength)
{
    const auto path = quant::simulate_heston_path(
        SPOT, RATE, DIVIDEND_YIELD,
        MATURITY, STEPS, PARAMETERS);

    EXPECT_EQ(path.size(), STEPS + 1);
}

TEST(HestonTest, StartsAtInitialState)
{
    const auto path = quant::simulate_heston_path(
        SPOT, RATE, DIVIDEND_YIELD,
        MATURITY, STEPS, PARAMETERS);

    EXPECT_DOUBLE_EQ(path.front().time, 0.0);
    EXPECT_DOUBLE_EQ(path.front().asset_price, SPOT);
    EXPECT_DOUBLE_EQ(
        path.front().variance,
        PARAMETERS.initial_variance);
}

TEST(HestonTest, AssetPricesRemainPositive)
{
    const auto path = quant::simulate_heston_path(
        SPOT, RATE, DIVIDEND_YIELD,
        MATURITY, STEPS, PARAMETERS);

    for (const auto& point : path)
        EXPECT_GT(point.asset_price, 0.0);
}

TEST(HestonTest, AssetPricesRemainFinite)
{
    const auto path = quant::simulate_heston_path(
        SPOT, RATE, DIVIDEND_YIELD,
        MATURITY, STEPS, PARAMETERS);

    for (const auto& point : path)
        EXPECT_TRUE(std::isfinite(point.asset_price));
}

TEST(HestonTest, VarianceRemainsFinite)
{
    const auto path = quant::simulate_heston_path(
        SPOT, RATE, DIVIDEND_YIELD,
        MATURITY, STEPS, PARAMETERS);

    for (const auto& point : path)
        EXPECT_TRUE(std::isfinite(point.variance));
}

TEST(HestonTest, TimeIncreasesCorrectly)
{
    const auto path = quant::simulate_heston_path(
        SPOT, RATE, DIVIDEND_YIELD,
        MATURITY, STEPS, PARAMETERS);

    for (std::size_t i = 0; i <= STEPS; ++i)
    {
        EXPECT_NEAR(
            path[i].time,
            static_cast<double>(i) * MATURITY / STEPS,
            1e-12);
    }

    EXPECT_NEAR(path.back().time, MATURITY, 1e-12);
}

TEST(HestonTest, ReproducibleWithSameSeed)
{
    const auto path1 = quant::simulate_heston_path(
        SPOT, RATE, DIVIDEND_YIELD,
        MATURITY, STEPS, PARAMETERS, 12345);

    const auto path2 = quant::simulate_heston_path(
        SPOT, RATE, DIVIDEND_YIELD,
        MATURITY, STEPS, PARAMETERS, 12345);

    ASSERT_EQ(path1.size(), path2.size());

    for (std::size_t i = 0; i < path1.size(); ++i)
    {
        EXPECT_DOUBLE_EQ(
            path1[i].asset_price,
            path2[i].asset_price);

        EXPECT_DOUBLE_EQ(
            path1[i].variance,
            path2[i].variance);
    }
}

TEST(HestonTest, DifferentSeedsProduceDifferentPaths)
{
    const auto path1 = quant::simulate_heston_path(
        SPOT, RATE, DIVIDEND_YIELD,
        MATURITY, STEPS, PARAMETERS, 12345);

    const auto path2 = quant::simulate_heston_path(
        SPOT, RATE, DIVIDEND_YIELD,
        MATURITY, STEPS, PARAMETERS, 54321);

    EXPECT_NE(path1[1].asset_price, path2[1].asset_price);
}

TEST(HestonTest, AcceptsNegativeInterestRate)
{
    const auto path = quant::simulate_heston_path(
        SPOT, -0.02, DIVIDEND_YIELD,
        MATURITY, STEPS, PARAMETERS);

    EXPECT_EQ(path.size(), STEPS + 1);
}

TEST(HestonTest, AcceptsZeroDividendYield)
{
    const auto path = quant::simulate_heston_path(
        SPOT, RATE, 0.0,
        MATURITY, STEPS, PARAMETERS);

    EXPECT_EQ(path.size(), STEPS + 1);
}

TEST(HestonTest, SupportsZeroInitialVariance)
{
    auto parameters = PARAMETERS;
    parameters.initial_variance = 0.0;

    const auto path = quant::simulate_heston_path(
        SPOT, RATE, DIVIDEND_YIELD,
        MATURITY, STEPS, parameters);

    EXPECT_DOUBLE_EQ(path.front().variance, 0.0);
}

TEST(HestonTest, SupportsZeroVolatilityOfVariance)
{
    auto parameters = PARAMETERS;
    parameters.volatility_of_variance = 0.0;

    const auto path = quant::simulate_heston_path(
        SPOT, RATE, DIVIDEND_YIELD,
        MATURITY, STEPS, parameters);

    for (const auto& point : path)
        EXPECT_TRUE(std::isfinite(point.variance));
}

TEST(HestonTest, SupportsPerfectCorrelation)
{
    auto parameters = PARAMETERS;
    parameters.correlation = 1.0;

    const auto path = quant::simulate_heston_path(
        SPOT, RATE, DIVIDEND_YIELD,
        MATURITY, STEPS, parameters);

    EXPECT_EQ(path.size(), STEPS + 1);
}

TEST(HestonTest, SupportsNegativePerfectCorrelation)
{
    auto parameters = PARAMETERS;
    parameters.correlation = -1.0;

    const auto path = quant::simulate_heston_path(
        SPOT, RATE, DIVIDEND_YIELD,
        MATURITY, STEPS, parameters);

    EXPECT_EQ(path.size(), STEPS + 1);
}

TEST(HestonTest, RejectsNonPositiveSpot)
{
    EXPECT_THROW(
        quant::simulate_heston_path(
            0.0, RATE, DIVIDEND_YIELD,
            MATURITY, STEPS, PARAMETERS),
        std::invalid_argument);
}

TEST(HestonTest, RejectsNonPositiveMaturity)
{
    EXPECT_THROW(
        quant::simulate_heston_path(
            SPOT, RATE, DIVIDEND_YIELD,
            0.0, STEPS, PARAMETERS),
        std::invalid_argument);
}

TEST(HestonTest, RejectsZeroSteps)
{
    EXPECT_THROW(
        quant::simulate_heston_path(
            SPOT, RATE, DIVIDEND_YIELD,
            MATURITY, 0, PARAMETERS),
        std::invalid_argument);
}

TEST(HestonTest, RejectsNegativeInitialVariance)
{
    auto parameters = PARAMETERS;
    parameters.initial_variance = -0.01;

    EXPECT_THROW(
        quant::simulate_heston_path(
            SPOT, RATE, DIVIDEND_YIELD,
            MATURITY, STEPS, parameters),
        std::invalid_argument);
}

TEST(HestonTest, RejectsInvalidMeanReversionRate)
{
    auto parameters = PARAMETERS;
    parameters.mean_reversion_rate = 0.0;

    EXPECT_THROW(
        quant::simulate_heston_path(
            SPOT, RATE, DIVIDEND_YIELD,
            MATURITY, STEPS, parameters),
        std::invalid_argument);
}

TEST(HestonTest, RejectsInvalidLongRunVariance)
{
    auto parameters = PARAMETERS;
    parameters.long_run_variance = 0.0;

    EXPECT_THROW(
        quant::simulate_heston_path(
            SPOT, RATE, DIVIDEND_YIELD,
            MATURITY, STEPS, parameters),
        std::invalid_argument);
}

TEST(HestonTest, RejectsNegativeVolatilityOfVariance)
{
    auto parameters = PARAMETERS;
    parameters.volatility_of_variance = -0.1;

    EXPECT_THROW(
        quant::simulate_heston_path(
            SPOT, RATE, DIVIDEND_YIELD,
            MATURITY, STEPS, parameters),
        std::invalid_argument);
}

TEST(HestonTest, RejectsInvalidCorrelation)
{
    auto parameters = PARAMETERS;
    parameters.correlation = 1.1;

    EXPECT_THROW(
        quant::simulate_heston_path(
            SPOT, RATE, DIVIDEND_YIELD,
            MATURITY, STEPS, parameters),
        std::invalid_argument);

    parameters.correlation = -1.1;

    EXPECT_THROW(
        quant::simulate_heston_path(
            SPOT, RATE, DIVIDEND_YIELD,
            MATURITY, STEPS, parameters),
        std::invalid_argument);
}

TEST(HestonTest, RejectsNonFiniteInputs)
{
    auto parameters = PARAMETERS;
    const double nan =
        std::numeric_limits<double>::quiet_NaN();

    parameters.correlation = nan;

    EXPECT_THROW(
        quant::simulate_heston_path(
            SPOT, RATE, DIVIDEND_YIELD,
            MATURITY, STEPS, parameters),
        std::invalid_argument);

    parameters = PARAMETERS;

    EXPECT_THROW(
        quant::simulate_heston_path(
            SPOT, nan, DIVIDEND_YIELD,
            MATURITY, STEPS, parameters),
        std::invalid_argument);
}

TEST(HestonTest, SupportsSingleTimeStep)
{
    const auto path = quant::simulate_heston_path(
        SPOT, RATE, DIVIDEND_YIELD,
        MATURITY, 1, PARAMETERS);

    EXPECT_EQ(path.size(), 2);
    EXPECT_DOUBLE_EQ(path.front().time, 0.0);
    EXPECT_DOUBLE_EQ(path.back().time, MATURITY);
}

} // namespace
