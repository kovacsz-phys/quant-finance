#include "quant/vasicek.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {

const quant::VasicekParameters parameters{
    0.6,   // mean reversion rate
    0.08,  // long-run rate
    0.03   // volatility
};

TEST(VasicekTest, ReturnsCorrectPathLength)
{
    const auto path =
        quant::simulate_vasicek_path(0.05, 5.0, 100, parameters);

    EXPECT_EQ(path.size(), 101);
}

TEST(VasicekTest, StartsAtInitialState)
{
    const auto path =
        quant::simulate_vasicek_path(0.05, 5.0, 100, parameters);

    EXPECT_DOUBLE_EQ(path.front().time, 0.0);
    EXPECT_DOUBLE_EQ(path.front().short_rate, 0.05);
}

TEST(VasicekTest, EndsAtRequestedMaturity)
{
    const auto path =
        quant::simulate_vasicek_path(0.05, 5.0, 100, parameters);

    EXPECT_DOUBLE_EQ(path.back().time, 5.0);
}

TEST(VasicekTest, TimeIncreasesCorrectly)
{
    constexpr std::size_t steps = 20;
    constexpr double maturity = 2.0;

    const auto path =
        quant::simulate_vasicek_path(0.05, maturity, steps, parameters);

    ASSERT_EQ(path.size(), steps + 1);

    for (std::size_t i = 1; i < path.size(); ++i)
        EXPECT_GT(path[i].time, path[i - 1].time);
}

TEST(VasicekTest, ReproducibleWithSameSeed)
{
    const auto first =
        quant::simulate_vasicek_path(0.05, 5.0, 100, parameters, 12345);

    const auto second =
        quant::simulate_vasicek_path(0.05, 5.0, 100, parameters, 12345);

    ASSERT_EQ(first.size(), second.size());

    for (std::size_t i = 0; i < first.size(); ++i)
    {
        EXPECT_DOUBLE_EQ(first[i].time, second[i].time);
        EXPECT_DOUBLE_EQ(first[i].short_rate, second[i].short_rate);
    }
}

TEST(VasicekTest, DifferentSeedsProduceDifferentPaths)
{
    const auto first =
        quant::simulate_vasicek_path(0.05, 5.0, 100, parameters, 1);

    const auto second =
        quant::simulate_vasicek_path(0.05, 5.0, 100, parameters, 2);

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

TEST(VasicekTest, PathRatesAreFinite)
{
    const auto path =
        quant::simulate_vasicek_path(0.05, 5.0, 1000, parameters);

    for (const auto& point : path)
        EXPECT_TRUE(std::isfinite(point.short_rate));
}

TEST(VasicekTest, ZeroVolatilityProducesDeterministicPath)
{
    const quant::VasicekParameters deterministic_parameters{
        0.6, 0.08, 0.0
    };

    const double initial_rate = 0.05;
    const auto path = quant::simulate_vasicek_path(
        initial_rate, 2.0, 20, deterministic_parameters);

    ASSERT_EQ(path.size(), 21);

    for (const auto& point : path)
    {
        const double expected = quant::vasicek_expected_rate(
            initial_rate, point.time, deterministic_parameters);

        EXPECT_NEAR(point.short_rate, expected, 1e-14);
    }
}

TEST(VasicekTest, AllowsNegativeShortRates)
{
    const auto path =
        quant::simulate_vasicek_path(-0.01, 1.0, 100, parameters);

    EXPECT_DOUBLE_EQ(path.front().short_rate, -0.01);
}

TEST(VasicekTest, ExpectedRateAtZeroEqualsInitialRate)
{
    const double expected =
        quant::vasicek_expected_rate(0.05, 0.0, parameters);

    EXPECT_DOUBLE_EQ(expected, 0.05);
}

TEST(VasicekTest, ExpectedRateMovesTowardsLongRunRate)
{
    const double initial_rate = 0.02;

    const double expected =
        quant::vasicek_expected_rate(initial_rate, 10.0, parameters);

    EXPECT_GT(expected, initial_rate);
    EXPECT_NEAR(expected, parameters.long_run_rate, 0.001);
}

TEST(VasicekTest, ExpectedRateMatchesAnalyticalFormula)
{
    const double initial_rate = 0.05;
    const double time = 2.0;

    const double expected =
        parameters.long_run_rate
        + (initial_rate - parameters.long_run_rate)
            * std::exp(-parameters.mean_reversion_rate * time);

    EXPECT_NEAR(
        quant::vasicek_expected_rate(initial_rate, time, parameters),
        expected,
        1e-14);
}

TEST(VasicekTest, RateVarianceAtZeroIsZero)
{
    EXPECT_DOUBLE_EQ(quant::vasicek_rate_variance(0.0, parameters), 0.0);
}

TEST(VasicekTest, RateVarianceMatchesAnalyticalFormula)
{
    const double time = 3.0;
    const double kappa = parameters.mean_reversion_rate;
    const double sigma = parameters.volatility;

    const double expected =
        sigma * sigma * (1.0 - std::exp(-2.0 * kappa * time))
        / (2.0 * kappa);

    EXPECT_NEAR(
        quant::vasicek_rate_variance(time, parameters),
        expected,
        1e-14);
}

TEST(VasicekTest, RateVarianceIncreasesWithTime)
{
    const double variance_short =
        quant::vasicek_rate_variance(1.0, parameters);

    const double variance_long =
        quant::vasicek_rate_variance(5.0, parameters);

    EXPECT_GT(variance_long, variance_short);
}

TEST(VasicekTest, SimulatedTransitionMatchesAnalyticalMoments)
{
    constexpr std::size_t samples = 20000;
    constexpr double initial_rate = 0.05;
    constexpr double maturity = 2.0;

    double sum = 0.0;
    double sum_squared = 0.0;

    for (std::size_t i = 0; i < samples; ++i)
    {
        const auto path = quant::simulate_vasicek_path(
            initial_rate, maturity, 1, parameters,
            static_cast<std::uint64_t>(i + 1));

        const double rate = path.back().short_rate;
        sum += rate;
        sum_squared += rate * rate;
    }

    const double sample_mean = sum / static_cast<double>(samples);
    const double sample_variance =
        sum_squared / static_cast<double>(samples)
        - sample_mean * sample_mean;

    const double theoretical_mean =
        quant::vasicek_expected_rate(initial_rate, maturity, parameters);

    const double theoretical_variance =
        quant::vasicek_rate_variance(maturity, parameters);

    EXPECT_NEAR(sample_mean, theoretical_mean, 0.0005);
    EXPECT_NEAR(sample_variance, theoretical_variance, 0.00015);
}

TEST(VasicekTest, ZeroCouponBondPriceAtZeroMaturityIsOne)
{
    EXPECT_DOUBLE_EQ(
        quant::vasicek_zero_coupon_bond_price(0.05, 0.0, parameters),
        1.0);
}

TEST(VasicekTest, ZeroCouponBondPriceIsPositive)
{
    const double price =
        quant::vasicek_zero_coupon_bond_price(0.05, 5.0, parameters);

    EXPECT_TRUE(std::isfinite(price));
    EXPECT_GT(price, 0.0);
}

TEST(VasicekTest, ZeroCouponBondPriceIsBelowOneForPositiveRates)
{
    const double price =
        quant::vasicek_zero_coupon_bond_price(0.05, 5.0, parameters);

    EXPECT_LT(price, 1.0);
}

TEST(VasicekTest, ZeroVolatilityBondPriceMatchesDeterministicDiscounting)
{
    const quant::VasicekParameters deterministic_parameters{
        0.6, 0.08, 0.0
    };

    const double initial_rate = 0.05;
    const double maturity = 5.0;
    const double kappa = deterministic_parameters.mean_reversion_rate;
    const double theta = deterministic_parameters.long_run_rate;

    const double integrated_rate =
        theta * maturity
        + (initial_rate - theta)
            * (1.0 - std::exp(-kappa * maturity)) / kappa;

    const double expected_price = std::exp(-integrated_rate);

    const double actual_price = quant::vasicek_zero_coupon_bond_price(
        initial_rate, maturity, deterministic_parameters);

    EXPECT_NEAR(actual_price, expected_price, 1e-13);
}

TEST(VasicekTest, BondPriceDecreasesWithMaturity)
{
    const double short_price =
        quant::vasicek_zero_coupon_bond_price(0.05, 1.0, parameters);

    const double long_price =
        quant::vasicek_zero_coupon_bond_price(0.05, 5.0, parameters);

    EXPECT_GT(short_price, long_price);
}

TEST(VasicekTest, RejectsZeroMeanReversionRate)
{
    const quant::VasicekParameters invalid{0.0, 0.08, 0.03};

    EXPECT_THROW(
        quant::simulate_vasicek_path(0.05, 1.0, 10, invalid),
        std::invalid_argument);
}

TEST(VasicekTest, RejectsNegativeVolatility)
{
    const quant::VasicekParameters invalid{0.6, 0.08, -0.03};

    EXPECT_THROW(
        quant::simulate_vasicek_path(0.05, 1.0, 10, invalid),
        std::invalid_argument);
}

TEST(VasicekTest, RejectsNonFiniteParameters)
{
    const quant::VasicekParameters invalid{
        0.6, std::numeric_limits<double>::quiet_NaN(), 0.03
    };

    EXPECT_THROW(
        quant::vasicek_expected_rate(0.05, 1.0, invalid),
        std::invalid_argument);
}

TEST(VasicekTest, RejectsNonFiniteInitialRate)
{
    EXPECT_THROW(
        quant::simulate_vasicek_path(
            std::numeric_limits<double>::infinity(),
            1.0, 10, parameters),
        std::invalid_argument);
}

TEST(VasicekTest, RejectsNonPositiveSimulationMaturity)
{
    EXPECT_THROW(
        quant::simulate_vasicek_path(0.05, 0.0, 10, parameters),
        std::invalid_argument);

    EXPECT_THROW(
        quant::simulate_vasicek_path(0.05, -1.0, 10, parameters),
        std::invalid_argument);
}

TEST(VasicekTest, RejectsZeroSimulationSteps)
{
    EXPECT_THROW(
        quant::simulate_vasicek_path(0.05, 1.0, 0, parameters),
        std::invalid_argument);
}

TEST(VasicekTest, RejectsNegativeTimeForExpectedRate)
{
    EXPECT_THROW(
        quant::vasicek_expected_rate(0.05, -1.0, parameters),
        std::invalid_argument);
}

TEST(VasicekTest, RejectsNegativeTimeForRateVariance)
{
    EXPECT_THROW(
        quant::vasicek_rate_variance(-1.0, parameters),
        std::invalid_argument);
}

TEST(VasicekTest, RejectsNegativeBondMaturity)
{
    EXPECT_THROW(
        quant::vasicek_zero_coupon_bond_price(0.05, -1.0, parameters),
        std::invalid_argument);
}


TEST(VasicekTest, BondPriceDecreasesWithInitialRate)
{
    const double maturity = 5.0;
    const double low_rate = 0.03;
    const double high_rate = 0.07;

    const double low_rate_price =
        quant::vasicek_zero_coupon_bond_price(
            low_rate, maturity, parameters);

    const double high_rate_price =
        quant::vasicek_zero_coupon_bond_price(
            high_rate, maturity, parameters);

    EXPECT_GT(low_rate_price, high_rate_price);
}

} // namespace

TEST(VasicekTest, MonteCarloDiscountFactorsMatchAnalyticalBondPrice)
{
    constexpr double initial_rate = 0.04;
    constexpr double maturity = 5.0;
    constexpr std::size_t steps = 192;
    constexpr std::size_t simulations = 6000;
    constexpr std::uint64_t seed = 42000;

    const quant::VasicekParameters model_parameters{
        0.6, 0.05, 0.015
    };

    const double analytical_price =
        quant::vasicek_zero_coupon_bond_price(
            initial_rate, maturity, model_parameters);

    double mean = 0.0;
    double sum_squared_deviations = 0.0;

    const double dt = maturity / static_cast<double>(steps);

    for (std::size_t i = 0; i < simulations; ++i)
    {
        const auto path = quant::simulate_vasicek_path(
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
