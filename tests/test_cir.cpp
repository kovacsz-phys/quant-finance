#include "quant/cir.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {

const quant::CIRParameters standard_parameters{
    1.5, 0.05, 0.12
};

} // namespace

TEST(CIRTest, ReturnsCorrectPathLength)
{
    const auto path = quant::simulate_cir_path(
        0.04, 2.0, 100, standard_parameters);

    EXPECT_EQ(path.size(), 101);
}

TEST(CIRTest, StartsAtInitialState)
{
    const auto path = quant::simulate_cir_path(
        0.04, 1.0, 50, standard_parameters);

    EXPECT_DOUBLE_EQ(path.front().time, 0.0);
    EXPECT_DOUBLE_EQ(path.front().short_rate, 0.04);
}

TEST(CIRTest, EndsAtRequestedMaturity)
{
    const auto path = quant::simulate_cir_path(
        0.04, 3.0, 100, standard_parameters);

    EXPECT_DOUBLE_EQ(path.back().time, 3.0);
}

TEST(CIRTest, TimeIncreasesCorrectly)
{
    const double maturity = 2.0;
    const std::size_t steps = 20;

    const auto path = quant::simulate_cir_path(
        0.04, maturity, steps, standard_parameters);

    for (std::size_t i = 1; i < path.size(); ++i)
    {
        EXPECT_GT(path[i].time, path[i - 1].time);
        EXPECT_NEAR(
            path[i].time - path[i - 1].time,
            maturity / static_cast<double>(steps),
            1e-12);
    }
}

TEST(CIRTest, ReproducibleWithSameSeed)
{
    const auto first = quant::simulate_cir_path(
        0.04, 2.0, 100, standard_parameters, 12345);

    const auto second = quant::simulate_cir_path(
        0.04, 2.0, 100, standard_parameters, 12345);

    ASSERT_EQ(first.size(), second.size());

    for (std::size_t i = 0; i < first.size(); ++i)
        EXPECT_DOUBLE_EQ(first[i].short_rate, second[i].short_rate);
}

TEST(CIRTest, DifferentSeedsProduceDifferentPaths)
{
    const auto first = quant::simulate_cir_path(
        0.04, 1.0, 50, standard_parameters, 1);

    const auto second = quant::simulate_cir_path(
        0.04, 1.0, 50, standard_parameters, 2);

    ASSERT_EQ(first.size(), second.size());

    bool different = false;

    for (std::size_t i = 1; i < first.size(); ++i)
    {
        if (first[i].short_rate != second[i].short_rate)
        {
            different = true;
            break;
        }
    }

    EXPECT_TRUE(different);
}

TEST(CIRTest, SimulatedRatesAreNonNegative)
{
    const auto path = quant::simulate_cir_path(
        0.04, 10.0, 1000, standard_parameters);

    for (const auto& point : path)
    {
        EXPECT_GE(point.short_rate, 0.0);
        EXPECT_TRUE(std::isfinite(point.short_rate));
    }
}

TEST(CIRTest, ZeroVolatilityProducesDeterministicPath)
{
    const quant::CIRParameters parameters{1.5, 0.05, 0.0};

    const auto path = quant::simulate_cir_path(
        0.04, 2.0, 20, parameters);

    for (std::size_t i = 0; i < path.size(); ++i)
    {
        const double expected =
            parameters.long_run_rate
            + (0.04 - parameters.long_run_rate)
                * std::exp(-parameters.mean_reversion_rate * path[i].time);

        EXPECT_NEAR(path[i].short_rate, expected, 1e-13);
    }
}

TEST(CIRTest, SupportsZeroInitialRate)
{
    const auto path = quant::simulate_cir_path(
        0.0, 1.0, 100, standard_parameters);

    EXPECT_DOUBLE_EQ(path.front().short_rate, 0.0);

    for (const auto& point : path)
        EXPECT_GE(point.short_rate, 0.0);
}

TEST(CIRTest, ExpectedRateAtZeroEqualsInitialRate)
{
    EXPECT_DOUBLE_EQ(
        quant::cir_expected_rate(0.04, 0.0, standard_parameters),
        0.04);
}

TEST(CIRTest, ExpectedRateMovesTowardsLongRunRate)
{
    const double initial_rate = 0.10;

    const double expected = quant::cir_expected_rate(
        initial_rate, 2.0, standard_parameters);

    EXPECT_LT(expected, initial_rate);
    EXPECT_GT(expected, standard_parameters.long_run_rate);
}

TEST(CIRTest, ExpectedRateMatchesAnalyticalFormula)
{
    const double initial_rate = 0.04;
    const double time = 1.25;

    const double expected =
        0.05 + (initial_rate - 0.05) * std::exp(-1.5 * time);

    EXPECT_NEAR(
        quant::cir_expected_rate(initial_rate, time, standard_parameters),
        expected,
        1e-14);
}

TEST(CIRTest, RateVarianceAtZeroIsZero)
{
    EXPECT_DOUBLE_EQ(
        quant::cir_rate_variance(0.04, 0.0, standard_parameters),
        0.0);
}

TEST(CIRTest, RateVarianceMatchesAnalyticalFormula)
{
    const double initial_rate = 0.04;
    const double time = 1.0;
    const double kappa = 1.5;
    const double theta = 0.05;
    const double sigma = 0.12;

    const double decay = std::exp(-kappa * time);

    const double expected =
        initial_rate * sigma * sigma * decay * (1.0 - decay) / kappa
        + theta * sigma * sigma
            * (1.0 - decay) * (1.0 - decay) / (2.0 * kappa);

    EXPECT_NEAR(
        quant::cir_rate_variance(
            initial_rate, time, standard_parameters),
        expected,
        1e-15);
}

TEST(CIRTest, RateVarianceIsNonNegative)
{
    for (double time : {0.0, 0.1, 0.5, 1.0, 5.0, 20.0})
    {
        EXPECT_GE(
            quant::cir_rate_variance(0.04, time, standard_parameters),
            0.0);
    }
}

TEST(CIRTest, SimulatedTransitionMatchesAnalyticalMoments)
{
    constexpr std::size_t samples = 30000;
    constexpr double initial_rate = 0.04;
    constexpr double maturity = 1.0;

    double sum = 0.0;
    double sum_squared = 0.0;

    for (std::size_t i = 0; i < samples; ++i)
    {
        const auto path = quant::simulate_cir_path(
            initial_rate,
            maturity,
            1,
            standard_parameters,
            static_cast<std::uint64_t>(i + 1));

        const double rate = path.back().short_rate;
        sum += rate;
        sum_squared += rate * rate;
    }

    const double sample_mean = sum / static_cast<double>(samples);

    const double sample_variance =
        sum_squared / static_cast<double>(samples)
        - sample_mean * sample_mean;

    const double expected_mean =
        quant::cir_expected_rate(
            initial_rate, maturity, standard_parameters);

    const double expected_variance =
        quant::cir_rate_variance(
            initial_rate, maturity, standard_parameters);

    EXPECT_NEAR(sample_mean, expected_mean, 0.00035);
    EXPECT_NEAR(sample_variance, expected_variance, 0.00002);
}

TEST(CIRTest, ZeroCouponBondPriceAtZeroMaturityIsOne)
{
    EXPECT_DOUBLE_EQ(
        quant::cir_zero_coupon_bond_price(
            0.04, 0.0, standard_parameters),
        1.0);
}

TEST(CIRTest, ZeroCouponBondPriceIsPositive)
{
    const double price = quant::cir_zero_coupon_bond_price(
        0.04, 5.0, standard_parameters);

    EXPECT_GT(price, 0.0);
    EXPECT_TRUE(std::isfinite(price));
}

TEST(CIRTest, ZeroCouponBondPriceMatchesReferenceValue)
{
    const quant::CIRParameters parameters{0.6, 0.08, 0.12};

    const double price = quant::cir_zero_coupon_bond_price(
        0.05, 5.0, parameters);

    EXPECT_NEAR(price, 0.7053997049204159, 1e-12);
}

TEST(CIRTest, ZeroVolatilityBondPriceMatchesDeterministicDiscounting)
{
    const quant::CIRParameters parameters{1.5, 0.05, 0.0};

    const double initial_rate = 0.04;
    const double maturity = 3.0;

    const double B =
        (1.0 - std::exp(-1.5 * maturity)) / 1.5;

    const double expected =
        std::exp(-0.05 * maturity - (initial_rate - 0.05) * B);

    EXPECT_NEAR(
        quant::cir_zero_coupon_bond_price(
            initial_rate, maturity, parameters),
        expected,
        1e-13);
}

TEST(CIRTest, BondPriceDecreasesWithMaturity)
{
    const double short_price = quant::cir_zero_coupon_bond_price(
        0.04, 1.0, standard_parameters);

    const double long_price = quant::cir_zero_coupon_bond_price(
        0.04, 5.0, standard_parameters);

    EXPECT_GT(short_price, long_price);
}

TEST(CIRTest, BondPriceDecreasesWithInitialRate)
{
    const double low_rate_price = quant::cir_zero_coupon_bond_price(
        0.02, 5.0, standard_parameters);

    const double high_rate_price = quant::cir_zero_coupon_bond_price(
        0.08, 5.0, standard_parameters);

    EXPECT_GT(low_rate_price, high_rate_price);
}

TEST(CIRTest, FellerConditionIsSatisfied)
{
    const quant::CIRParameters parameters{1.5, 0.05, 0.12};

    EXPECT_TRUE(quant::cir_satisfies_feller_condition(parameters));
}

TEST(CIRTest, FellerConditionCanBeViolated)
{
    const quant::CIRParameters parameters{0.5, 0.02, 0.2};

    EXPECT_FALSE(quant::cir_satisfies_feller_condition(parameters));
}

TEST(CIRTest, FellerConditionAllowsEquality)
{
    const quant::CIRParameters parameters{1.0, 0.125, 0.5};

    EXPECT_TRUE(quant::cir_satisfies_feller_condition(parameters));
}

TEST(CIRTest, RejectsZeroMeanReversionRate)
{
    const quant::CIRParameters parameters{0.0, 0.05, 0.12};

    EXPECT_THROW(
        quant::simulate_cir_path(0.04, 1.0, 10, parameters),
        std::invalid_argument);
}

TEST(CIRTest, RejectsNonPositiveLongRunRate)
{
    const quant::CIRParameters parameters{1.5, 0.0, 0.12};

    EXPECT_THROW(
        quant::simulate_cir_path(0.04, 1.0, 10, parameters),
        std::invalid_argument);
}

TEST(CIRTest, RejectsNegativeVolatility)
{
    const quant::CIRParameters parameters{1.5, 0.05, -0.12};

    EXPECT_THROW(
        quant::simulate_cir_path(0.04, 1.0, 10, parameters),
        std::invalid_argument);
}

TEST(CIRTest, RejectsNonFiniteParameters)
{
    const quant::CIRParameters parameters{
        1.5,
        0.05,
        std::numeric_limits<double>::infinity()
    };

    EXPECT_THROW(
        quant::simulate_cir_path(0.04, 1.0, 10, parameters),
        std::invalid_argument);
}

TEST(CIRTest, RejectsNegativeInitialRate)
{
    EXPECT_THROW(
        quant::simulate_cir_path(
            -0.01, 1.0, 10, standard_parameters),
        std::invalid_argument);
}

TEST(CIRTest, RejectsNonFiniteInitialRate)
{
    EXPECT_THROW(
        quant::simulate_cir_path(
            std::numeric_limits<double>::quiet_NaN(),
            1.0, 10, standard_parameters),
        std::invalid_argument);
}

TEST(CIRTest, RejectsNonPositiveSimulationMaturity)
{
    EXPECT_THROW(
        quant::simulate_cir_path(
            0.04, 0.0, 10, standard_parameters),
        std::invalid_argument);
}

TEST(CIRTest, RejectsZeroSimulationSteps)
{
    EXPECT_THROW(
        quant::simulate_cir_path(
            0.04, 1.0, 0, standard_parameters),
        std::invalid_argument);
}

TEST(CIRTest, RejectsNegativeTimeForExpectedRate)
{
    EXPECT_THROW(
        quant::cir_expected_rate(
            0.04, -1.0, standard_parameters),
        std::invalid_argument);
}

TEST(CIRTest, RejectsNegativeTimeForRateVariance)
{
    EXPECT_THROW(
        quant::cir_rate_variance(
            0.04, -1.0, standard_parameters),
        std::invalid_argument);
}

TEST(CIRTest, RejectsNegativeBondMaturity)
{
    EXPECT_THROW(
        quant::cir_zero_coupon_bond_price(
            0.04, -1.0, standard_parameters),
        std::invalid_argument);
}

TEST(CIRTest, RejectsInvalidParametersInFellerCheck)
{
    const quant::CIRParameters parameters{0.0, 0.05, 0.12};

    EXPECT_THROW(
        quant::cir_satisfies_feller_condition(parameters),
        std::invalid_argument);
}

TEST(CIRTest, BondPriceConvergesToDeterministicLimit)
{
    const double initial_rate = 0.04;
    const double maturity = 5.0;

    const quant::CIRParameters deterministic_parameters{
        1.5, 0.05, 0.0
    };

    const quant::CIRParameters low_volatility_parameters{
        1.5, 0.05, 1.0e-5
    };

    const double deterministic_price =
        quant::cir_zero_coupon_bond_price(
            initial_rate, maturity, deterministic_parameters);

    const double low_volatility_price =
        quant::cir_zero_coupon_bond_price(
            initial_rate, maturity, low_volatility_parameters);

    EXPECT_NEAR(
        low_volatility_price,
        deterministic_price,
        1.0e-8);
}

TEST(CIRTest, MonteCarloDiscountFactorsMatchAnalyticalBondPrice)
{
    constexpr double initial_rate = 0.04;
    constexpr double maturity = 5.0;
    constexpr std::size_t steps = 192;
    constexpr std::size_t simulations = 6000;
    constexpr std::uint64_t seed = 84000;

    const quant::CIRParameters model_parameters{
        0.7, 0.05, 0.08
    };

    const double analytical_price =
        quant::cir_zero_coupon_bond_price(
            initial_rate, maturity, model_parameters);

    double mean = 0.0;
    double sum_squared_deviations = 0.0;

    const double dt = maturity / static_cast<double>(steps);

    for (std::size_t i = 0; i < simulations; ++i)
    {
        const auto path = quant::simulate_cir_path(
            initial_rate, maturity, steps,
            model_parameters, seed + i);

        double integrated_rate =
            0.5 * path.front().short_rate
            + 0.5 * path.back().short_rate;

        for (std::size_t j = 1; j < steps; ++j)
            integrated_rate += path[j].short_rate;

        const double discount_factor =
            std::exp(-integrated_rate * dt);

        const double delta = discount_factor - mean;
        mean += delta / static_cast<double>(i + 1);

        sum_squared_deviations +=
            delta * (discount_factor - mean);
    }

    const double sample_variance =
        sum_squared_deviations /
        static_cast<double>(simulations - 1);

    const double standard_error =
        std::sqrt(sample_variance / static_cast<double>(simulations));

    EXPECT_NEAR(
        mean,
        analytical_price,
        5.0 * standard_error + 2.0e-4);
}
