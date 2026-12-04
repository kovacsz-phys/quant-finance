#include "quant/local_volatility.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {

using quant::ImpliedVolatilitySurface;
using quant::LocalVolatilitySurface;

constexpr double SPOT = 100.0;
constexpr double RATE = 0.05;
constexpr double DIVIDEND_YIELD = 0.0;
constexpr double VOLATILITY = 0.20;

ImpliedVolatilitySurface make_constant_surface()
{
    std::vector<double> strikes;
    std::vector<double> maturities;

    for (int k = 60; k <= 140; k += 2)
    {
        strikes.push_back(static_cast<double>(k));
    }

    for (int i = 0; i <= 38; ++i)
    {
        maturities.push_back(0.1 + 0.05 * i);
    }

    std::vector<std::vector<double>> volatilities(
        maturities.size(),
        std::vector<double>(strikes.size(), VOLATILITY));

    return ImpliedVolatilitySurface(
        strikes,
        maturities,
        volatilities);
}

} // anonymous namespace

TEST(LocalVolatilityTest, RecoversConstantVolatility)
{
    const auto implied_surface = make_constant_surface();

    const LocalVolatilitySurface local_surface(
        implied_surface,
        SPOT,
        RATE,
        DIVIDEND_YIELD);

    const double result =
        local_surface.local_volatility_at_grid_point(20, 18);

    EXPECT_NEAR(result, VOLATILITY, 5e-3);
}

TEST(LocalVolatilityTest, PreservesGridDimensions)
{
    const auto implied_surface = make_constant_surface();

    const LocalVolatilitySurface local_surface(
        implied_surface,
        SPOT,
        RATE,
        DIVIDEND_YIELD);

    EXPECT_EQ(
        local_surface.strikes().size(),
        implied_surface.strikes().size());

    EXPECT_EQ(
        local_surface.maturities().size(),
        implied_surface.maturities().size());

    EXPECT_EQ(
        local_surface.local_volatility_grid().size(),
        implied_surface.maturities().size());

    EXPECT_EQ(
        local_surface.local_volatility_grid().front().size(),
        implied_surface.strikes().size());
}

TEST(LocalVolatilityTest, BoundaryValuesAreUnavailable)
{
    const auto implied_surface = make_constant_surface();

    const LocalVolatilitySurface local_surface(
        implied_surface,
        SPOT,
        RATE,
        DIVIDEND_YIELD);

    EXPECT_THROW(
        local_surface.local_volatility_at_grid_point(0, 18),
        std::domain_error);

    EXPECT_THROW(
        local_surface.local_volatility_at_grid_point(20, 0),
        std::domain_error);
}

TEST(LocalVolatilityTest, RejectsInvalidSpot)
{
    const auto implied_surface = make_constant_surface();

    EXPECT_THROW(
        LocalVolatilitySurface(
            implied_surface, 0.0, RATE, DIVIDEND_YIELD),
        std::invalid_argument);

    EXPECT_THROW(
        LocalVolatilitySurface(
            implied_surface,
            std::numeric_limits<double>::quiet_NaN(),
            RATE,
            DIVIDEND_YIELD),
        std::invalid_argument);
}

TEST(LocalVolatilityTest, RejectsNonFiniteRates)
{
    const auto implied_surface = make_constant_surface();

    EXPECT_THROW(
        LocalVolatilitySurface(
            implied_surface,
            SPOT,
            std::numeric_limits<double>::infinity(),
            DIVIDEND_YIELD),
        std::invalid_argument);

    EXPECT_THROW(
        LocalVolatilitySurface(
            implied_surface,
            SPOT,
            RATE,
            std::numeric_limits<double>::quiet_NaN()),
        std::invalid_argument);
}

TEST(LocalVolatilityTest, RejectsOutOfRangeGridIndices)
{
    const auto implied_surface = make_constant_surface();

    const LocalVolatilitySurface local_surface(
        implied_surface,
        SPOT,
        RATE,
        DIVIDEND_YIELD);

    EXPECT_THROW(
        local_surface.local_volatility_at_grid_point(100, 18),
        std::out_of_range);

    EXPECT_THROW(
        local_surface.local_volatility_at_grid_point(20, 100),
        std::out_of_range);
}

TEST(LocalVolatilityTest, InterpolatesAtGridPoint)
{
    const auto implied_surface = make_constant_surface();

    const LocalVolatilitySurface local_surface(
        implied_surface, SPOT, RATE, DIVIDEND_YIELD);

    const double expected =
        local_surface.local_volatility_at_grid_point(20, 18);

    EXPECT_NEAR(
        local_surface.local_volatility(100.0, 1.0),
        expected,
        1e-12);
}

TEST(LocalVolatilityTest, RecoversConstantVolatilityAtArbitraryPoints)
{
    const auto implied_surface = make_constant_surface();

    const LocalVolatilitySurface local_surface(
        implied_surface, SPOT, RATE, DIVIDEND_YIELD);

    EXPECT_NEAR(
        local_surface.local_volatility(95.0, 0.75),
        VOLATILITY,
        5e-3);

    EXPECT_NEAR(
        local_surface.local_volatility(110.0, 1.25),
        VOLATILITY,
        5e-3);
}

TEST(LocalVolatilityTest, ClampsValuesOutsideGrid)
{
    const auto implied_surface = make_constant_surface();

    const LocalVolatilitySurface local_surface(
        implied_surface, SPOT, RATE, DIVIDEND_YIELD);

    const double lower_boundary =
        local_surface.local_volatility(62.0, 0.15);

    const double lower_extrapolated =
        local_surface.local_volatility(10.0, 0.0);

    EXPECT_NEAR(lower_extrapolated, lower_boundary, 1e-12);

    const double upper_boundary =
        local_surface.local_volatility(138.0, 1.95);

    const double upper_extrapolated =
        local_surface.local_volatility(1000.0, 10.0);

    EXPECT_NEAR(upper_extrapolated, upper_boundary, 1e-12);
}

TEST(LocalVolatilityTest, RejectsInvalidInterpolationInputs)
{
    const auto implied_surface = make_constant_surface();

    const LocalVolatilitySurface local_surface(
        implied_surface, SPOT, RATE, DIVIDEND_YIELD);

    EXPECT_THROW(
        local_surface.local_volatility(0.0, 1.0),
        std::invalid_argument);

    EXPECT_THROW(
        local_surface.local_volatility(
            std::numeric_limits<double>::quiet_NaN(), 1.0),
        std::invalid_argument);

    EXPECT_THROW(
        local_surface.local_volatility(100.0, -0.1),
        std::invalid_argument);

    EXPECT_THROW(
        local_surface.local_volatility(
            100.0, std::numeric_limits<double>::infinity()),
        std::invalid_argument);
}