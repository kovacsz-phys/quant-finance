#include "quant/interest_rate_calibration.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <algorithm>
#include <limits>
#include <vector>

namespace {

const std::vector<double> maturities{
    0.5, 1.0, 2.0, 3.0, 5.0, 7.0, 10.0, 15.0
};

quant::ZeroCouponYieldCurve make_vasicek_curve(
    double initial_rate,
    const quant::VasicekParameters& parameters)
{
    quant::ZeroCouponYieldCurve curve;
    curve.maturities = maturities;

    for (double maturity : maturities)
    {
        const double price = quant::vasicek_zero_coupon_bond_price(
            initial_rate, maturity, parameters);

        curve.continuously_compounded_yields.push_back(
            -std::log(price) / maturity);
    }

    return curve;
}

quant::ZeroCouponYieldCurve make_cir_curve(
    double initial_rate,
    const quant::CIRParameters& parameters)
{
    quant::ZeroCouponYieldCurve curve;
    curve.maturities = maturities;

    for (double maturity : maturities)
    {
        const double price = quant::cir_zero_coupon_bond_price(
            initial_rate, maturity, parameters);

        curve.continuously_compounded_yields.push_back(
            -std::log(price) / maturity);
    }

    return curve;
}

} // namespace

TEST(InterestRateCalibrationTest, CalibratesVasicekToSyntheticYieldCurve)
{
    constexpr double initial_rate = 0.05;

    const quant::VasicekParameters true_parameters{
        0.6, 0.08, 0.03
    };

    const auto market_curve =
        make_vasicek_curve(initial_rate, true_parameters);

    const quant::VasicekParameters initial_guess{
        0.8, 0.06, 0.02
    };

    const quant::VasicekCalibrationBounds bounds{
        0.1, 1.5,
        0.02, 0.15,
        0.005, 0.08
    };

    const auto result = quant::calibrate_vasicek(
        initial_rate, market_curve, initial_guess, bounds);

    EXPECT_TRUE(result.converged);
    EXPECT_LT(result.root_mean_squared_error, 1e-7);

    for (std::size_t i = 0; i < maturities.size(); ++i)
    {
        const double price = quant::vasicek_zero_coupon_bond_price(
            initial_rate, maturities[i], result.parameters);

        const double model_yield = -std::log(price) / maturities[i];

        EXPECT_NEAR(
            model_yield,
            market_curve.continuously_compounded_yields[i],
            1e-7);
    }
}

TEST(InterestRateCalibrationTest, CalibratesCIRToSyntheticYieldCurve)
{
    constexpr double initial_rate = 0.04;

    const quant::CIRParameters true_parameters{
        1.5, 0.05, 0.12
    };

    const auto market_curve =
        make_cir_curve(initial_rate, true_parameters);

    const quant::CIRParameters initial_guess{
        1.0, 0.07, 0.08
    };

    const quant::CIRCalibrationBounds bounds{
        0.3, 3.0,
        0.02, 0.10,
        0.03, 0.25
    };

    const auto result = quant::calibrate_cir(
        initial_rate, market_curve, initial_guess, bounds);

    EXPECT_TRUE(result.converged);
    EXPECT_LT(result.root_mean_squared_error, 1e-7);

    for (std::size_t i = 0; i < maturities.size(); ++i)
    {
        const double price = quant::cir_zero_coupon_bond_price(
            initial_rate, maturities[i], result.parameters);

        const double model_yield = -std::log(price) / maturities[i];

        EXPECT_NEAR(
            model_yield,
            market_curve.continuously_compounded_yields[i],
            1e-7);
    }
}

TEST(InterestRateCalibrationTest, RejectsMarketCurveWithDuplicateMaturities)
{
    const quant::ZeroCouponYieldCurve invalid_curve{
        {1.0, 2.0, 2.0},
        {0.03, 0.035, 0.04}
    };

    const quant::VasicekParameters guess{0.6, 0.08, 0.03};

    const quant::VasicekCalibrationBounds bounds{
        0.1, 1.5,
        0.02, 0.15,
        0.005, 0.08
    };

    EXPECT_THROW(
        quant::calibrate_vasicek(
            0.05, invalid_curve, guess, bounds),
        std::invalid_argument);
}

TEST(InterestRateCalibrationTest, RejectsNonFiniteMarketYield)
{
    const quant::ZeroCouponYieldCurve invalid_curve{
        {1.0, 2.0, 3.0},
        {0.03, std::numeric_limits<double>::quiet_NaN(), 0.04}
    };

    const quant::VasicekParameters guess{0.6, 0.08, 0.03};

    const quant::VasicekCalibrationBounds bounds{
        0.1, 1.5,
        0.02, 0.15,
        0.005, 0.08
    };

    EXPECT_THROW(
        quant::calibrate_vasicek(
            0.05, invalid_curve, guess, bounds),
        std::invalid_argument);
}

TEST(InterestRateCalibrationTest, RejectsMismatchedCurveDimensions)
{
    const quant::ZeroCouponYieldCurve curve{
        {1.0, 2.0, 3.0, 4.0},
        {0.03, 0.035, 0.04}
    };

    const quant::VasicekParameters guess{0.6, 0.08, 0.03};

    const quant::VasicekCalibrationBounds bounds{
        0.1, 1.5, 0.02, 0.15, 0.005, 0.08
    };

    EXPECT_THROW(
        quant::calibrate_vasicek(0.05, curve, guess, bounds),
        std::invalid_argument);
}

TEST(InterestRateCalibrationTest, RejectsInsufficientMarketMaturities)
{
    const quant::ZeroCouponYieldCurve curve{
        {1.0, 2.0},
        {0.03, 0.035}
    };

    const quant::VasicekParameters guess{0.6, 0.08, 0.03};

    const quant::VasicekCalibrationBounds bounds{
        0.1, 1.5, 0.02, 0.15, 0.005, 0.08
    };

    EXPECT_THROW(
        quant::calibrate_vasicek(0.05, curve, guess, bounds),
        std::invalid_argument);
}

TEST(InterestRateCalibrationTest, RejectsNonPositiveMaturity)
{
    const quant::ZeroCouponYieldCurve curve{
        {0.5, 0.0, 3.0},
        {0.03, 0.035, 0.04}
    };

    const quant::VasicekParameters guess{0.6, 0.08, 0.03};

    const quant::VasicekCalibrationBounds bounds{
        0.1, 1.5, 0.02, 0.15, 0.005, 0.08
    };

    EXPECT_THROW(
        quant::calibrate_vasicek(0.05, curve, guess, bounds),
        std::invalid_argument);
}

TEST(InterestRateCalibrationTest, RejectsNegativeMaturity)
{
    const quant::ZeroCouponYieldCurve curve{
        {0.5, -1.0, 3.0},
        {0.03, 0.035, 0.04}
    };

    const quant::VasicekParameters guess{0.6, 0.08, 0.03};

    const quant::VasicekCalibrationBounds bounds{
        0.1, 1.5, 0.02, 0.15, 0.005, 0.08
    };

    EXPECT_THROW(
        quant::calibrate_vasicek(0.05, curve, guess, bounds),
        std::invalid_argument);
}

TEST(InterestRateCalibrationTest, RejectsNonFiniteMaturity)
{
    const quant::ZeroCouponYieldCurve curve{
        {0.5, std::numeric_limits<double>::infinity(), 3.0},
        {0.03, 0.035, 0.04}
    };

    const quant::VasicekParameters guess{0.6, 0.08, 0.03};

    const quant::VasicekCalibrationBounds bounds{
        0.1, 1.5, 0.02, 0.15, 0.005, 0.08
    };

    EXPECT_THROW(
        quant::calibrate_vasicek(0.05, curve, guess, bounds),
        std::invalid_argument);
}

TEST(InterestRateCalibrationTest, RejectsInvalidMeanReversionBounds)
{
    const quant::VasicekParameters guess{0.6, 0.08, 0.03};

    const quant::VasicekCalibrationBounds bounds{
        0.0, 1.5, 0.02, 0.15, 0.005, 0.08
    };

    const quant::ZeroCouponYieldCurve curve{
        {1.0, 2.0, 3.0},
        {0.03, 0.035, 0.04}
    };

    EXPECT_THROW(
        quant::calibrate_vasicek(0.05, curve, guess, bounds),
        std::invalid_argument);
}

TEST(InterestRateCalibrationTest, RejectsNegativeMinimumVolatility)
{
    const quant::VasicekParameters guess{0.6, 0.08, 0.03};

    const quant::VasicekCalibrationBounds bounds{
        0.1, 1.5, 0.02, 0.15, -0.01, 0.08
    };

    const quant::ZeroCouponYieldCurve curve{
        {1.0, 2.0, 3.0},
        {0.03, 0.035, 0.04}
    };

    EXPECT_THROW(
        quant::calibrate_vasicek(0.05, curve, guess, bounds),
        std::invalid_argument);
}

TEST(InterestRateCalibrationTest, RejectsInitialGuessOutsideBounds)
{
    const quant::VasicekParameters guess{2.0, 0.08, 0.03};

    const quant::VasicekCalibrationBounds bounds{
        0.1, 1.5, 0.02, 0.15, 0.005, 0.08
    };

    const quant::ZeroCouponYieldCurve curve{
        {1.0, 2.0, 3.0},
        {0.03, 0.035, 0.04}
    };

    EXPECT_THROW(
        quant::calibrate_vasicek(0.05, curve, guess, bounds),
        std::invalid_argument);
}

TEST(InterestRateCalibrationTest, RejectsNegativeCIRInitialRate)
{
    const quant::CIRParameters guess{1.5, 0.05, 0.12};

    const quant::CIRCalibrationBounds bounds{
        0.3, 3.0, 0.02, 0.10, 0.03, 0.25
    };

    const quant::ZeroCouponYieldCurve curve{
        {1.0, 2.0, 3.0},
        {0.03, 0.035, 0.04}
    };

    EXPECT_THROW(
        quant::calibrate_cir(-0.01, curve, guess, bounds),
        std::invalid_argument);
}

TEST(InterestRateCalibrationTest, RejectsNonPositiveCIRLongRunRateBounds)
{
    const quant::CIRParameters guess{1.5, 0.05, 0.12};

    const quant::CIRCalibrationBounds bounds{
        0.3, 3.0, 0.0, 0.10, 0.03, 0.25
    };

    const quant::ZeroCouponYieldCurve curve{
        {1.0, 2.0, 3.0},
        {0.03, 0.035, 0.04}
    };

    EXPECT_THROW(
        quant::calibrate_cir(0.04, curve, guess, bounds),
        std::invalid_argument);
}

TEST(InterestRateCalibrationTest, RejectsZeroOptimizerIterations)
{
    const quant::VasicekParameters guess{0.6, 0.08, 0.03};

    const quant::VasicekCalibrationBounds bounds{
        0.1, 1.5, 0.02, 0.15, 0.005, 0.08
    };

    const quant::ZeroCouponYieldCurve curve{
        {1.0, 2.0, 3.0},
        {0.03, 0.035, 0.04}
    };

    const quant::InterestRateCalibrationOptions options{
        0, 1e-8
    };

    EXPECT_THROW(
        quant::calibrate_vasicek(
            0.05, curve, guess, bounds, options),
        std::invalid_argument);
}

TEST(InterestRateCalibrationTest, CalibratesVasicekAtZeroVolatilityBoundary)
{
    constexpr double initial_rate = 0.05;

    const quant::VasicekParameters true_parameters{
        0.6, 0.08, 0.0
    };

    const auto market_curve =
        make_vasicek_curve(initial_rate, true_parameters);

    const quant::VasicekParameters initial_guess{
        0.8, 0.06, 0.02
    };

    const quant::VasicekCalibrationBounds bounds{
        0.1, 1.5,
        0.02, 0.15,
        0.0, 0.08
    };

    const auto result = quant::calibrate_vasicek(
        initial_rate, market_curve, initial_guess, bounds);

    EXPECT_TRUE(result.converged);
    EXPECT_LT(result.root_mean_squared_error, 1e-7);
    EXPECT_LT(result.parameters.volatility, 5e-4);
}

TEST(InterestRateCalibrationTest, CalibratesCIRAtZeroVolatilityBoundary)
{
    constexpr double initial_rate = 0.04;

    const quant::CIRParameters true_parameters{
        1.5, 0.05, 0.0
    };

    const auto market_curve =
        make_cir_curve(initial_rate, true_parameters);

    const quant::CIRParameters initial_guess{
        1.0, 0.07, 0.08
    };

    const quant::CIRCalibrationBounds bounds{
        0.3, 3.0,
        0.02, 0.10,
        0.0, 0.25
    };

    const auto result = quant::calibrate_cir(
        initial_rate, market_curve, initial_guess, bounds);

    EXPECT_TRUE(result.converged);
    EXPECT_LT(result.root_mean_squared_error, 1e-7);
    EXPECT_LT(result.parameters.volatility, 5e-4);
}

TEST(InterestRateCalibrationTest, ReportsNonConvergenceWhenIterationLimitIsReached)
{
    constexpr double initial_rate = 0.05;

    const quant::VasicekParameters true_parameters{
        0.6, 0.08, 0.03
    };

    const auto market_curve =
        make_vasicek_curve(initial_rate, true_parameters);

    const quant::VasicekParameters initial_guess{
        0.8, 0.06, 0.02
    };

    const quant::VasicekCalibrationBounds bounds{
        0.1, 1.5,
        0.02, 0.15,
        0.005, 0.08
    };

    const quant::InterestRateCalibrationOptions options{
        1, 1e-12
    };

    const auto result = quant::calibrate_vasicek(
        initial_rate, market_curve, initial_guess, bounds, options);

    EXPECT_FALSE(result.converged);
    EXPECT_EQ(result.iterations, 1u);
    EXPECT_TRUE(std::isfinite(result.root_mean_squared_error));
}

TEST(InterestRateCalibrationTest, AcceptsUnsortedMarketMaturities)
{
    constexpr double initial_rate = 0.05;

    const quant::VasicekParameters true_parameters{
        0.6, 0.08, 0.03
    };

    auto curve = make_vasicek_curve(initial_rate, true_parameters);

    std::reverse(curve.maturities.begin(), curve.maturities.end());
    std::reverse(
        curve.continuously_compounded_yields.begin(),
        curve.continuously_compounded_yields.end());

    const quant::VasicekParameters initial_guess{
        0.8, 0.06, 0.02
    };

    const quant::VasicekCalibrationBounds bounds{
        0.1, 1.5,
        0.02, 0.15,
        0.005, 0.08
    };

    const auto result = quant::calibrate_vasicek(
        initial_rate, curve, initial_guess, bounds);

    EXPECT_TRUE(result.converged);
    EXPECT_LT(result.root_mean_squared_error, 1e-7);
}
