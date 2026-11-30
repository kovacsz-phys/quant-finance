#include "quant/gbm.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace {

constexpr double SPOT = 100.0;
constexpr double RATE = 0.05;
constexpr double VOLATILITY = 0.20;
constexpr double MATURITY = 1.0;
constexpr std::size_t STEPS = 252;

// Path contains the initial price plus one price per time step.
TEST(GBMTest, ReturnsCorrectPathLength)
{
    const auto path = quant::simulate_gbm_path(
        SPOT, RATE, VOLATILITY, MATURITY, STEPS);

    EXPECT_EQ(path.size(), STEPS + 1);
}

// The first element must equal the initial asset price.
TEST(GBMTest, StartsAtInitialSpotPrice)
{
    const auto path = quant::simulate_gbm_path(
        SPOT, RATE, VOLATILITY, MATURITY, STEPS);

    EXPECT_DOUBLE_EQ(path.front(), SPOT);
}

// Every simulated GBM price must be strictly positive.
TEST(GBMTest, AllPricesArePositive)
{
    const auto path = quant::simulate_gbm_path(
        SPOT, RATE, VOLATILITY, MATURITY, STEPS);

    for (double price : path)
        EXPECT_GT(price, 0.0);
}

// Every simulated price must be finite.
TEST(GBMTest, AllPricesAreFinite)
{
    const auto path = quant::simulate_gbm_path(
        SPOT, RATE, VOLATILITY, MATURITY, STEPS);

    for (double price : path)
        EXPECT_TRUE(std::isfinite(price));
}

// Identical seeds must produce identical paths.
TEST(GBMTest, ReproducibleWithSameSeed)
{
    const auto path1 = quant::simulate_gbm_path(
        SPOT, RATE, VOLATILITY, MATURITY, STEPS, 12345);

    const auto path2 = quant::simulate_gbm_path(
        SPOT, RATE, VOLATILITY, MATURITY, STEPS, 12345);

    EXPECT_EQ(path1, path2);
}

// Different seeds should normally produce different paths.
TEST(GBMTest, DifferentSeedsProduceDifferentPaths)
{
    const auto path1 = quant::simulate_gbm_path(
        SPOT, RATE, VOLATILITY, MATURITY, STEPS, 12345);

    const auto path2 = quant::simulate_gbm_path(
        SPOT, RATE, VOLATILITY, MATURITY, STEPS, 54321);

    EXPECT_NE(path1, path2);
}

// Zero interest rate is valid.
TEST(GBMTest, AcceptsZeroInterestRate)
{
    const auto path = quant::simulate_gbm_path(
        SPOT, 0.0, VOLATILITY, MATURITY, STEPS);

    EXPECT_EQ(path.size(), STEPS + 1);
}

// Negative interest rates are valid.
TEST(GBMTest, AcceptsNegativeInterestRate)
{
    const auto path = quant::simulate_gbm_path(
        SPOT, -0.02, VOLATILITY, MATURITY, STEPS);

    EXPECT_EQ(path.size(), STEPS + 1);
}

// Zero time steps must be rejected.
TEST(GBMTest, RejectsZeroSteps)
{
    EXPECT_THROW(
        quant::simulate_gbm_path(
            SPOT, RATE, VOLATILITY, MATURITY, 0),
        std::invalid_argument);
}

// Non-positive spot prices must be rejected.
TEST(GBMTest, RejectsNonPositiveSpot)
{
    EXPECT_THROW(
        quant::simulate_gbm_path(
            0.0, RATE, VOLATILITY, MATURITY, STEPS),
        std::invalid_argument);

    EXPECT_THROW(
        quant::simulate_gbm_path(
            -100.0, RATE, VOLATILITY, MATURITY, STEPS),
        std::invalid_argument);
}

// Non-positive volatility must be rejected.
TEST(GBMTest, RejectsNonPositiveVolatility)
{
    EXPECT_THROW(
        quant::simulate_gbm_path(
            SPOT, RATE, 0.0, MATURITY, STEPS),
        std::invalid_argument);

    EXPECT_THROW(
        quant::simulate_gbm_path(
            SPOT, RATE, -0.2, MATURITY, STEPS),
        std::invalid_argument);
}

// Non-positive maturity must be rejected.
TEST(GBMTest, RejectsNonPositiveMaturity)
{
    EXPECT_THROW(
        quant::simulate_gbm_path(
            SPOT, RATE, VOLATILITY, 0.0, STEPS),
        std::invalid_argument);
}

// Non-finite parameters must be rejected.
TEST(GBMTest, RejectsNonFiniteInputs)
{
    const double nan =
        std::numeric_limits<double>::quiet_NaN();

    const double infinity =
        std::numeric_limits<double>::infinity();

    EXPECT_THROW(
        quant::simulate_gbm_path(
            nan, RATE, VOLATILITY, MATURITY, STEPS),
        std::invalid_argument);

    EXPECT_THROW(
        quant::simulate_gbm_path(
            SPOT, infinity, VOLATILITY, MATURITY, STEPS),
        std::invalid_argument);

    EXPECT_THROW(
        quant::simulate_gbm_path(
            SPOT, RATE, infinity, MATURITY, STEPS),
        std::invalid_argument);

    EXPECT_THROW(
        quant::simulate_gbm_path(
            SPOT, RATE, VOLATILITY, nan, STEPS),
        std::invalid_argument);
}

// A one-step path must contain exactly two prices.
TEST(GBMTest, SupportsSingleTimeStep)
{
    const auto path = quant::simulate_gbm_path(
        SPOT, RATE, VOLATILITY, MATURITY, 1);

    EXPECT_EQ(path.size(), 2);
    EXPECT_DOUBLE_EQ(path.front(), SPOT);
}

} // namespace