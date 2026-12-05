#include "quant/sabr.hpp"
#include "quant/sabr_calibration.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace quant {
namespace {

TEST(SABRTest, ReturnsCorrectNumberOfPathPoints)
{
    const SABRParameters parameters{0.20, 0.5, -0.3, 0.4};

    const auto path =
        simulate_sabr_path(100.0, 1.0, 100, parameters);

    ASSERT_EQ(path.size(), 101);
    EXPECT_DOUBLE_EQ(path.front().time, 0.0);
    EXPECT_DOUBLE_EQ(path.front().forward, 100.0);
    EXPECT_DOUBLE_EQ(path.front().volatility, 0.20);
    EXPECT_NEAR(path.back().time, 1.0, 1e-12);
}

TEST(SABRTest, ReproducibleWithSameSeed)
{
    const SABRParameters parameters{0.20, 0.7, -0.5, 0.3};

    const auto first =
        simulate_sabr_path(100.0, 1.0, 100, parameters, 12345);

    const auto second =
        simulate_sabr_path(100.0, 1.0, 100, parameters, 12345);

    ASSERT_EQ(first.size(), second.size());

    for (std::size_t i = 0; i < first.size(); ++i)
    {
        EXPECT_DOUBLE_EQ(first[i].forward, second[i].forward);
        EXPECT_DOUBLE_EQ(first[i].volatility, second[i].volatility);
        EXPECT_DOUBLE_EQ(first[i].time, second[i].time);
    }
}

TEST(SABRTest, VolatilityRemainsPositive)
{
    const SABRParameters parameters{0.20, 0.5, 0.0, 0.8};

    const auto path =
        simulate_sabr_path(100.0, 2.0, 1000, parameters);

    for (const auto& point : path)
    {
        EXPECT_GT(point.volatility, 0.0);
        EXPECT_TRUE(std::isfinite(point.volatility));
    }
}

TEST(SABRTest, ZeroVolatilityOfVolatilityKeepsVolatilityConstant)
{
    const SABRParameters parameters{0.25, 0.5, 0.2, 0.0};

    const auto path =
        simulate_sabr_path(100.0, 1.0, 100, parameters);

    for (const auto& point : path)
    {
        EXPECT_DOUBLE_EQ(point.volatility, 0.25);
    }
}

TEST(SABRTest, BetaZeroAllowsNegativeForwards)
{
    const SABRParameters parameters{2.0, 0.0, 0.0, 0.0};

    const auto path =
        simulate_sabr_path(0.0, 1.0, 1, parameters, 42);

    ASSERT_EQ(path.size(), 2);
    EXPECT_TRUE(std::isfinite(path.back().forward));
}

TEST(SABRTest, BetaOneKeepsForwardPositive)
{
    const SABRParameters parameters{0.3, 1.0, -0.5, 0.4};

    const auto path =
        simulate_sabr_path(100.0, 1.0, 1000, parameters);

    for (const auto& point : path)
    {
        EXPECT_GT(point.forward, 0.0);
    }
}

TEST(SABRTest, RejectsNonPositiveAlpha)
{
    const SABRParameters parameters{0.0, 0.5, 0.0, 0.2};

    EXPECT_THROW(
        simulate_sabr_path(100.0, 1.0, 100, parameters),
        std::invalid_argument);
}

TEST(SABRTest, RejectsBetaOutsideUnitInterval)
{
    const SABRParameters parameters{0.2, 1.1, 0.0, 0.2};

    EXPECT_THROW(
        simulate_sabr_path(100.0, 1.0, 100, parameters),
        std::invalid_argument);
}

TEST(SABRTest, RejectsCorrelationOutsideUnitInterval)
{
    const SABRParameters parameters{0.2, 0.5, 1.1, 0.2};

    EXPECT_THROW(
        simulate_sabr_path(100.0, 1.0, 100, parameters),
        std::invalid_argument);
}

TEST(SABRTest, RejectsNegativeVolatilityOfVolatility)
{
    const SABRParameters parameters{0.2, 0.5, 0.0, -0.1};

    EXPECT_THROW(
        simulate_sabr_path(100.0, 1.0, 100, parameters),
        std::invalid_argument);
}

TEST(SABRTest, RejectsNonPositiveInitialForwardForPositiveBeta)
{
    const SABRParameters parameters{0.2, 0.5, 0.0, 0.2};

    EXPECT_THROW(
        simulate_sabr_path(0.0, 1.0, 100, parameters),
        std::invalid_argument);
}

TEST(SABRTest, RejectsZeroMaturity)
{
    const SABRParameters parameters{0.2, 0.5, 0.0, 0.2};

    EXPECT_THROW(
        simulate_sabr_path(100.0, 0.0, 100, parameters),
        std::invalid_argument);
}

TEST(SABRTest, RejectsZeroSteps)
{
    const SABRParameters parameters{0.2, 0.5, 0.0, 0.2};

    EXPECT_THROW(
        simulate_sabr_path(100.0, 1.0, 0, parameters),
        std::invalid_argument);
}

TEST(SABRTest, RejectsNonFiniteInputs)
{
    const SABRParameters parameters{0.2, 0.5, 0.0, 0.2};

    EXPECT_THROW(
        simulate_sabr_path(
            100.0, 1.0, 100,
            SABRParameters{
                0.2,
                0.5,
                0.0,
                std::numeric_limits<double>::quiet_NaN()
            }),
        std::invalid_argument);
}


TEST(SABRTest, SimulatedBrownianIncrementsHaveCorrectCorrelation)
{
    constexpr std::size_t steps = 30000;
    constexpr double maturity = 1.0;
    constexpr double dt = maturity / static_cast<double>(steps);
    constexpr double sqrt_dt = std::sqrt(dt);

    constexpr double initial_forward = 100.0;
    constexpr double initial_volatility = 0.3;
    constexpr double nu = 0.8;
    constexpr double expected_rho = -0.65;

    const SABRParameters parameters{
        initial_volatility, 0.0, expected_rho, nu
    };

    const auto path = simulate_sabr_path(
        initial_forward, maturity, steps, parameters, 12345);

    ASSERT_EQ(path.size(), steps + 1);

    double sum_forward = 0.0;
    double sum_volatility = 0.0;
    double sum_forward_squared = 0.0;
    double sum_volatility_squared = 0.0;
    double sum_product = 0.0;

    for (std::size_t i = 1; i < path.size(); ++i)
    {
        const double z_forward =
            (path[i].forward - path[i - 1].forward)
            / (path[i - 1].volatility * sqrt_dt);

        const double z_volatility =
            (std::log(path[i].volatility / path[i - 1].volatility)
             + 0.5 * nu * nu * dt)
            / (nu * sqrt_dt);

        sum_forward += z_forward;
        sum_volatility += z_volatility;
        sum_forward_squared += z_forward * z_forward;
        sum_volatility_squared += z_volatility * z_volatility;
        sum_product += z_forward * z_volatility;
    }

    const double n = static_cast<double>(steps);

    const double covariance =
        sum_product / n
        - (sum_forward / n) * (sum_volatility / n);

    const double variance_forward =
        sum_forward_squared / n
        - std::pow(sum_forward / n, 2);

    const double variance_volatility =
        sum_volatility_squared / n
        - std::pow(sum_volatility / n, 2);

    const double estimated_correlation =
        covariance / std::sqrt(
            variance_forward * variance_volatility);

    EXPECT_NEAR(estimated_correlation, expected_rho, 0.025);
}


TEST(SABRTest, LognormalApproximationAtTheMoney)
{
    const SABRParameters parameters{0.20, 0.5, -0.3, 0.4};

    const double volatility =
        sabr_lognormal_implied_volatility(
            100.0, 100.0, 1.0, parameters);

    EXPECT_NEAR(volatility, 0.02022475, 1e-8);
}

TEST(SABRTest, LognormalApproximationAwayFromTheMoney)
{
    const SABRParameters parameters{0.20, 0.5, -0.3, 0.4};

    EXPECT_NEAR(
        sabr_lognormal_implied_volatility(
            100.0, 80.0, 1.0, parameters),
        0.04625303478061392,
        1e-10);

    EXPECT_NEAR(
        sabr_lognormal_implied_volatility(
            100.0, 120.0, 1.0, parameters),
        0.0317064292095373,
        1e-10);
}

TEST(SABRTest, LognormalApproximationWithZeroVolOfVol)
{
    const SABRParameters parameters{0.20, 0.5, -0.3, 0.0};

    const double volatility =
        sabr_lognormal_implied_volatility(
            100.0, 100.0, 1.0, parameters);

    EXPECT_NEAR(volatility, 0.0200000833333333, 1e-12);
}

TEST(SABRTest, LognormalApproximationWithBetaOne)
{
    const SABRParameters parameters{0.20, 1.0, -0.3, 0.4};

    const double volatility =
        sabr_lognormal_implied_volatility(
            100.0, 100.0, 1.0, parameters);

    EXPECT_NEAR(volatility, 0.2011066666666667, 1e-12);
}

TEST(SABRTest, NormalApproximationAtTheMoney)
{
    const SABRParameters parameters{0.20, 0.0, -0.3, 0.4};

    const double volatility =
        sabr_normal_implied_volatility(
            100.0, 100.0, 1.0, parameters);

    EXPECT_NEAR(volatility, 0.2023066666666667, 1e-12);
}

TEST(SABRTest, NormalApproximationAwayFromTheMoney)
{
    const SABRParameters parameters{0.20, 0.0, -0.3, 0.4};

    const double volatility =
        sabr_normal_implied_volatility(
            100.0, 90.0, 1.0, parameters);

    EXPECT_NEAR(volatility, 1.1755333384836748, 1e-10);
}

TEST(SABRTest, NormalApproximationAllowsNegativeForwards)
{
    const SABRParameters parameters{0.20, 0.0, -0.3, 0.4};

    const double volatility =
        sabr_normal_implied_volatility(
            -10.0, 5.0, 1.0, parameters);

    EXPECT_NEAR(volatility, 1.3665592923458436, 1e-10);
}

TEST(SABRTest, LognormalApproximationRejectsBetaZero)
{
    const SABRParameters parameters{0.20, 0.0, -0.3, 0.4};

    EXPECT_THROW(
        sabr_lognormal_implied_volatility(
            100.0, 100.0, 1.0, parameters),
        std::invalid_argument);
}

TEST(SABRTest, NormalApproximationRejectsNonzeroBeta)
{
    const SABRParameters parameters{0.20, 0.5, -0.3, 0.4};

    EXPECT_THROW(
        sabr_normal_implied_volatility(
            100.0, 100.0, 1.0, parameters),
        std::invalid_argument);
}

TEST(SABRTest, LognormalApproximationRejectsNonPositiveForward)
{
    const SABRParameters parameters{0.20, 0.5, -0.3, 0.4};

    EXPECT_THROW(
        sabr_lognormal_implied_volatility(
            0.0, 100.0, 1.0, parameters),
        std::invalid_argument);
}

TEST(SABRTest, LognormalApproximationRejectsNonPositiveStrike)
{
    const SABRParameters parameters{0.20, 0.5, -0.3, 0.4};

    EXPECT_THROW(
        sabr_lognormal_implied_volatility(
            100.0, 0.0, 1.0, parameters),
        std::invalid_argument);
}

TEST(SABRTest, HaganApproximationRejectsPerfectCorrelation)
{
    const SABRParameters parameters{0.20, 0.5, 1.0, 0.4};

    EXPECT_THROW(
        sabr_lognormal_implied_volatility(
            100.0, 100.0, 1.0, parameters),
        std::invalid_argument);
}

TEST(SABRTest, HaganApproximationRejectsZeroMaturity)
{
    const SABRParameters parameters{0.20, 0.5, -0.3, 0.4};

    EXPECT_THROW(
        sabr_lognormal_implied_volatility(
            100.0, 100.0, 0.0, parameters),
        std::invalid_argument);
}

} // namespace
} // namespace quant

TEST(SABRTest, LognormalSmileMatchesIndividualCalculations)
{
    const quant::SABRParameters parameters{
        0.20, 0.5, -0.3, 0.4
    };

    const std::vector<double> strikes{
        80.0, 90.0, 100.0, 110.0, 120.0
    };

    const auto smile = quant::sabr_lognormal_smile(
        100.0, strikes, 1.0, parameters);

    ASSERT_EQ(smile.size(), strikes.size());

    for (std::size_t i = 0; i < strikes.size(); ++i)
    {
        EXPECT_DOUBLE_EQ(
            smile[i],
            quant::sabr_lognormal_implied_volatility(
                100.0, strikes[i], 1.0, parameters));
    }
}

TEST(SABRTest, LognormalSmilePreservesStrikeOrder)
{
    const quant::SABRParameters parameters{
        0.20, 0.5, -0.3, 0.4
    };

    const std::vector<double> strikes{
        110.0, 80.0, 100.0, 120.0, 90.0
    };

    const auto smile = quant::sabr_lognormal_smile(
        100.0, strikes, 1.0, parameters);

    ASSERT_EQ(smile.size(), strikes.size());

    for (std::size_t i = 0; i < strikes.size(); ++i)
    {
        EXPECT_DOUBLE_EQ(
            smile[i],
            quant::sabr_lognormal_implied_volatility(
                100.0, strikes[i], 1.0, parameters));
    }
}

TEST(SABRTest, LognormalSmileHandlesEmptyStrikeVector)
{
    const quant::SABRParameters parameters{
        0.20, 0.5, -0.3, 0.4
    };

    const std::vector<double> strikes;

    const auto smile = quant::sabr_lognormal_smile(
        100.0, strikes, 1.0, parameters);

    EXPECT_TRUE(smile.empty());
}

TEST(SABRTest, LognormalSmileRejectsInvalidStrike)
{
    const quant::SABRParameters parameters{
        0.20, 0.5, -0.3, 0.4
    };

    const std::vector<double> strikes{
        90.0, 100.0, 0.0, 110.0
    };

    EXPECT_THROW(
        quant::sabr_lognormal_smile(
            100.0, strikes, 1.0, parameters),
        std::invalid_argument);
}

TEST(SABRTest, NormalSmileMatchesIndividualCalculations)
{
    const quant::SABRParameters parameters{
        0.20, 0.0, -0.3, 0.4
    };

    const std::vector<double> strikes{
        -10.0, 0.0, 90.0, 100.0, 110.0
    };

    const auto smile = quant::sabr_normal_smile(
        100.0, strikes, 1.0, parameters);

    ASSERT_EQ(smile.size(), strikes.size());

    for (std::size_t i = 0; i < strikes.size(); ++i)
    {
        EXPECT_DOUBLE_EQ(
            smile[i],
            quant::sabr_normal_implied_volatility(
                100.0, strikes[i], 1.0, parameters));
    }
}

TEST(SABRTest, NormalSmilePreservesStrikeOrder)
{
    const quant::SABRParameters parameters{
        0.20, 0.0, -0.3, 0.4
    };

    const std::vector<double> strikes{
        110.0, -10.0, 100.0, 0.0, 90.0
    };

    const auto smile = quant::sabr_normal_smile(
        100.0, strikes, 1.0, parameters);

    ASSERT_EQ(smile.size(), strikes.size());

    for (std::size_t i = 0; i < strikes.size(); ++i)
    {
        EXPECT_DOUBLE_EQ(
            smile[i],
            quant::sabr_normal_implied_volatility(
                100.0, strikes[i], 1.0, parameters));
    }
}

TEST(SABRTest, NormalSmileHandlesEmptyStrikeVector)
{
    const quant::SABRParameters parameters{
        0.20, 0.0, -0.3, 0.4
    };

    const std::vector<double> strikes;

    const auto smile = quant::sabr_normal_smile(
        100.0, strikes, 1.0, parameters);

    EXPECT_TRUE(smile.empty());
}

TEST(SABRTest, NormalSmileRejectsNonFiniteStrike)
{
    const quant::SABRParameters parameters{
        0.20, 0.0, -0.3, 0.4
    };

    const std::vector<double> strikes{
        90.0,
        100.0,
        std::numeric_limits<double>::quiet_NaN()
    };

    EXPECT_THROW(
        quant::sabr_normal_smile(
            100.0, strikes, 1.0, parameters),
        std::invalid_argument);
}

TEST(SABRTest, LognormalSmileRejectsBetaZero)
{
    const quant::SABRParameters parameters{
        0.20, 0.0, -0.3, 0.4
    };

    const std::vector<double> strikes{90.0, 100.0, 110.0};

    EXPECT_THROW(
        quant::sabr_lognormal_smile(
            100.0, strikes, 1.0, parameters),
        std::invalid_argument);
}

TEST(SABRTest, NormalSmileRejectsNonzeroBeta)
{
    const quant::SABRParameters parameters{
        0.20, 0.5, -0.3, 0.4
    };

    const std::vector<double> strikes{90.0, 100.0, 110.0};

    EXPECT_THROW(
        quant::sabr_normal_smile(
            100.0, strikes, 1.0, parameters),
        std::invalid_argument);
}

TEST(SABRCalibrationTest, RecoversSyntheticMarketSmile)
{
    const quant::SABRParameters true_parameters{
        0.25, 0.7, -0.35, 0.55
    };

    const std::vector<double> strikes{
        70.0, 80.0, 90.0, 95.0, 100.0,
        105.0, 110.0, 120.0, 130.0
    };

    std::vector<double> market_volatilities;

    for (double strike : strikes)
    {
        market_volatilities.push_back(
            quant::sabr_lognormal_implied_volatility(
                100.0, strike, 1.0, true_parameters));
    }

    const quant::SABRParameters initial_guess{
        0.22, 0.7, -0.2, 0.4
    };

    const auto result = quant::calibrate_sabr_lognormal(
        100.0,
        strikes,
        market_volatilities,
        1.0,
        initial_guess,
        10000,
        1e-8);

    EXPECT_TRUE(result.converged);
    EXPECT_LT(result.root_mean_squared_error, 1e-7);
    EXPECT_DOUBLE_EQ(result.parameters.beta, initial_guess.beta);

    EXPECT_NEAR(result.parameters.alpha, true_parameters.alpha, 1e-4);
    EXPECT_NEAR(result.parameters.rho, true_parameters.rho, 1e-3);
    EXPECT_NEAR(result.parameters.nu, true_parameters.nu, 1e-3);
}

TEST(SABRCalibrationTest, ReturnsFiniteCalibrationResult)
{
    const quant::SABRParameters true_parameters{
        0.20, 0.5, -0.3, 0.4
    };

    const std::vector<double> strikes{
        80.0, 90.0, 100.0, 110.0, 120.0
    };

    std::vector<double> market_volatilities;

    for (double strike : strikes)
    {
        market_volatilities.push_back(
            quant::sabr_lognormal_implied_volatility(
                100.0, strike, 1.0, true_parameters));
    }

    const auto result = quant::calibrate_sabr_lognormal(
        100.0,
        strikes,
        market_volatilities,
        1.0,
        {0.18, 0.5, -0.2, 0.3},
        10000,
        1e-8);

    EXPECT_TRUE(std::isfinite(result.parameters.alpha));
    EXPECT_TRUE(std::isfinite(result.parameters.rho));
    EXPECT_TRUE(std::isfinite(result.parameters.nu));
    EXPECT_TRUE(std::isfinite(result.root_mean_squared_error));
    EXPECT_GE(result.root_mean_squared_error, 0.0);
}

TEST(SABRCalibrationTest, RejectsMismatchedInputSizes)
{
    EXPECT_THROW(
        quant::calibrate_sabr_lognormal(
            100.0,
            {90.0, 100.0, 110.0},
            {0.2, 0.19},
            1.0,
            {0.2, 0.5, -0.3, 0.4}),
        std::invalid_argument);
}

TEST(SABRCalibrationTest, RejectsFewerThanThreeStrikes)
{
    EXPECT_THROW(
        quant::calibrate_sabr_lognormal(
            100.0,
            {90.0, 100.0},
            {0.2, 0.19},
            1.0,
            {0.2, 0.5, -0.3, 0.4}),
        std::invalid_argument);
}

TEST(SABRCalibrationTest, RejectsDuplicateStrikes)
{
    EXPECT_THROW(
        quant::calibrate_sabr_lognormal(
            100.0,
            {90.0, 100.0, 100.0},
            {0.2, 0.19, 0.18},
            1.0,
            {0.2, 0.5, -0.3, 0.4}),
        std::invalid_argument);
}

TEST(SABRCalibrationTest, RejectsInvalidInitialBeta)
{
    EXPECT_THROW(
        quant::calibrate_sabr_lognormal(
            100.0,
            {90.0, 100.0, 110.0},
            {0.2, 0.19, 0.18},
            1.0,
            {0.2, 0.0, -0.3, 0.4}),
        std::invalid_argument);
}

TEST(SABRCalibrationTest, RejectsInitialParametersOutsideBounds)
{
    EXPECT_THROW(
        quant::calibrate_sabr_lognormal(
            100.0,
            {90.0, 100.0, 110.0},
            {0.2, 0.19, 0.18},
            1.0,
            {0.2, 0.5, -1.0, 0.4}),
        std::invalid_argument);
}

TEST(SABRCalibrationTest, RejectsZeroMaximumIterations)
{
    EXPECT_THROW(
        quant::calibrate_sabr_lognormal(
            100.0,
            {90.0, 100.0, 110.0},
            {0.2, 0.19, 0.18},
            1.0,
            {0.2, 0.5, -0.3, 0.4},
            0),
        std::invalid_argument);
}

TEST(SABRCalibrationTest, RejectsInvalidTolerance)
{
    EXPECT_THROW(
        quant::calibrate_sabr_lognormal(
            100.0,
            {90.0, 100.0, 110.0},
            {0.2, 0.19, 0.18},
            1.0,
            {0.2, 0.5, -0.3, 0.4},
            1000,
            0.0),
        std::invalid_argument);
}

TEST(SABRCalibrationTest, HandlesInitialGuessNearParameterBounds)
{
    const quant::SABRParameters true_parameters{
        0.25, 0.7, -0.35, 0.55
    };

    const std::vector<double> strikes{
        70.0, 80.0, 90.0, 100.0, 110.0, 120.0, 130.0
    };

    std::vector<double> market_volatilities;

    for (double strike : strikes)
    {
        market_volatilities.push_back(
            quant::sabr_lognormal_implied_volatility(
                100.0, strike, 1.0, true_parameters));
    }

    const auto result = quant::calibrate_sabr_lognormal(
        100.0,
        strikes,
        market_volatilities,
        1.0,
        {4.9, 0.7, 0.98, 4.9},
        10000,
        1e-8);

    EXPECT_TRUE(std::isfinite(result.parameters.alpha));
    EXPECT_TRUE(std::isfinite(result.parameters.rho));
    EXPECT_TRUE(std::isfinite(result.parameters.nu));

    EXPECT_GE(result.parameters.alpha, 1e-6);
    EXPECT_LE(result.parameters.alpha, 5.0);
    EXPECT_GE(result.parameters.rho, -0.999);
    EXPECT_LE(result.parameters.rho, 0.999);
    EXPECT_GE(result.parameters.nu, 0.0);
    EXPECT_LE(result.parameters.nu, 5.0);

    EXPECT_TRUE(std::isfinite(result.root_mean_squared_error));
}

TEST(SABRCalibrationTest, ReportsMaximumIterationLimit)
{
    const quant::SABRParameters parameters{
        0.25, 0.7, -0.35, 0.55
    };

    const std::vector<double> strikes{
        80.0, 90.0, 100.0, 110.0, 120.0
    };

    std::vector<double> market_volatilities;

    for (double strike : strikes)
    {
        market_volatilities.push_back(
            quant::sabr_lognormal_implied_volatility(
                100.0, strike, 1.0, parameters));
    }

    const auto result = quant::calibrate_sabr_lognormal(
        100.0,
        strikes,
        market_volatilities,
        1.0,
        parameters,
        1,
        1e-12);

    EXPECT_FALSE(result.converged);
    EXPECT_EQ(result.iterations, 1);
    EXPECT_NEAR(result.root_mean_squared_error, 0.0, 1e-12);
}

TEST(SABRCalibrationTest, HandlesLowerRhoBoundary)
{
    const quant::SABRParameters true_parameters{
        0.25, 0.7, -0.35, 0.55
    };

    const std::vector<double> strikes{
        70.0, 80.0, 90.0, 100.0, 110.0, 120.0, 130.0
    };

    std::vector<double> market_volatilities;

    for (double strike : strikes)
    {
        market_volatilities.push_back(
            quant::sabr_lognormal_implied_volatility(
                100.0, strike, 1.0, true_parameters));
    }

    const auto result = quant::calibrate_sabr_lognormal(
        100.0,
        strikes,
        market_volatilities,
        1.0,
        {0.25, 0.7, -0.999, 0.55},
        10000,
        1e-8);

    EXPECT_TRUE(std::isfinite(result.parameters.alpha));
    EXPECT_TRUE(std::isfinite(result.parameters.rho));
    EXPECT_TRUE(std::isfinite(result.parameters.nu));
    EXPECT_TRUE(std::isfinite(result.root_mean_squared_error));

    EXPECT_GE(result.parameters.rho, -0.999);
    EXPECT_LE(result.parameters.rho, 0.999);
}
