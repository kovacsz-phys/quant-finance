#include "quant/volatility_surface.hpp"

#include <gtest/gtest.h>
#include <cmath>

#include <stdexcept>
#include <limits>
#include <vector>

namespace {

using quant::ImpliedVolatilitySurface;

const std::vector<double> strikes{
    80.0, 100.0, 125.0
};

const std::vector<double> maturities{
    0.5, 1.0, 2.0
};

const std::vector<std::vector<double>> volatilities{
    {0.25, 0.22, 0.24},
    {0.23, 0.20, 0.22},
    {0.21, 0.19, 0.21}
};

ImpliedVolatilitySurface make_surface()
{
    return ImpliedVolatilitySurface(
        strikes, maturities, volatilities);
}

} // anonymous namespace

TEST(VolatilitySurfaceTest, ReturnsExactGridValues)
{
    const auto surface = make_surface();

    EXPECT_DOUBLE_EQ(
        surface.interpolate(100.0, 1.0),
        0.20);

    EXPECT_DOUBLE_EQ(
        surface.interpolate(80.0, 0.5),
        0.25);
}

TEST(VolatilitySurfaceTest, InterpolatesAlongLogStrike)
{
    const auto surface = make_surface();

    const double strike = std::sqrt(80.0 * 100.0);

    const double result =
        surface.interpolate(strike, 0.5);

    EXPECT_NEAR(result, 0.235, 1e-12);
}

TEST(VolatilitySurfaceTest, InterpolatesAlongMaturity)
{
    const auto surface = make_surface();

    const double result =
        surface.interpolate(100.0, 0.75);

    EXPECT_NEAR(result, 0.21, 1e-12);
}

TEST(VolatilitySurfaceTest, PerformsBilinearInterpolation)
{
    const auto surface = make_surface();

    const double strike = std::sqrt(80.0 * 100.0);

    const double result =
        surface.interpolate(strike, 0.75);

    EXPECT_NEAR(result, 0.225, 1e-12);
}

TEST(VolatilitySurfaceTest, SupportsGridBoundaries)
{
    const auto surface = make_surface();

    EXPECT_DOUBLE_EQ(
        surface.interpolate(125.0, 2.0),
        0.21);

    EXPECT_DOUBLE_EQ(
        surface.interpolate(80.0, 2.0),
        0.21);
}

TEST(VolatilitySurfaceTest, RejectsExtrapolation)
{
    const auto surface = make_surface();

    EXPECT_THROW(
        surface.interpolate(70.0, 1.0),
        std::out_of_range);

    EXPECT_THROW(
        surface.interpolate(100.0, 3.0),
        std::out_of_range);
}

TEST(VolatilitySurfaceTest, RejectsInvalidInterpolationInputs)
{
    const auto surface = make_surface();

    EXPECT_THROW(
        surface.interpolate(0.0, 1.0),
        std::invalid_argument);

    EXPECT_THROW(
        surface.interpolate(100.0, -1.0),
        std::invalid_argument);
}

TEST(VolatilitySurfaceTest, RejectsInvalidStrikeGrid)
{
    EXPECT_THROW(
        ImpliedVolatilitySurface(
            {80.0, 80.0, 125.0},
            maturities,
            volatilities),
        std::invalid_argument);
}

TEST(VolatilitySurfaceTest, RejectsInvalidMaturityGrid)
{
    EXPECT_THROW(
        ImpliedVolatilitySurface(
            strikes,
            {0.5, 0.5, 2.0},
            volatilities),
        std::invalid_argument);
}

TEST(VolatilitySurfaceTest, RejectsIncorrectMatrixDimensions)
{
    EXPECT_THROW(
        ImpliedVolatilitySurface(
            strikes,
            maturities,
            {{0.20, 0.21}, {0.22, 0.23}, {0.24, 0.25}}),
        std::invalid_argument);
}

TEST(VolatilitySurfaceTest, RejectsNonPositiveVolatility)
{
    EXPECT_THROW(
        ImpliedVolatilitySurface(
            strikes,
            maturities,
            {{0.20, 0.21, 0.22},
             {0.22, 0.0, 0.23},
             {0.24, 0.25, 0.26}}),
        std::invalid_argument);
}

TEST(VolatilitySurfaceTest, RejectsNonFiniteVolatility)
{
    EXPECT_THROW(
        ImpliedVolatilitySurface(
            strikes,
            maturities,
            {{0.20, 0.21, 0.22},
             {0.22, std::numeric_limits<double>::infinity(), 0.23},
             {0.24, 0.25, 0.26}}),
        std::invalid_argument);
}
