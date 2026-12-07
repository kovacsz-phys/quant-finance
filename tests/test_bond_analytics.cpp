#include "quant/bond_analytics.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

namespace quant {
namespace {

TEST(BondAnalyticsTest, CalculatesZeroCouponYield)
{
    const double maturity = 2.0;
    const double expected_yield = 0.05;
    const double price = std::exp(-expected_yield * maturity);

    EXPECT_NEAR(
        zero_coupon_yield(maturity, price),
        expected_yield,
        1.0e-12
    );
}

TEST(BondAnalyticsTest, AllowsNegativeYield)
{
    const double maturity = 3.0;
    const double expected_yield = -0.01;
    const double price = std::exp(-expected_yield * maturity);

    EXPECT_NEAR(
        zero_coupon_yield(maturity, price),
        expected_yield,
        1.0e-12
    );
}

TEST(BondAnalyticsTest, RejectsZeroMaturityForYield)
{
    EXPECT_THROW(zero_coupon_yield(0.0, 1.0), std::invalid_argument);
}

TEST(BondAnalyticsTest, RejectsInvalidYieldInputs)
{
    EXPECT_THROW(zero_coupon_yield(-1.0, 0.9), std::invalid_argument);
    EXPECT_THROW(zero_coupon_yield(
        std::numeric_limits<double>::infinity(), 0.9
    ), std::invalid_argument);
    EXPECT_THROW(zero_coupon_yield(1.0, 0.0), std::invalid_argument);
    EXPECT_THROW(zero_coupon_yield(1.0, -0.5), std::invalid_argument);
    EXPECT_THROW(zero_coupon_yield(
        1.0, std::numeric_limits<double>::infinity()
    ), std::invalid_argument);
}

TEST(BondAnalyticsTest, CalculatesForwardRate)
{
    const double start = 1.0;
    const double end = 3.0;
    const double expected_forward = 0.06;
    const double start_price = std::exp(-0.04 * start);
    const double end_price =
        start_price * std::exp(-expected_forward * (end - start));

    EXPECT_NEAR(
        forward_rate(start, end, start_price, end_price),
        expected_forward,
        1.0e-12
    );
}

TEST(BondAnalyticsTest, CalculatesForwardRateFromZeroMaturity)
{
    const double end = 2.0;
    const double expected_forward = 0.035;
    const double end_price = std::exp(-expected_forward * end);

    EXPECT_NEAR(
        forward_rate(0.0, end, 1.0, end_price),
        expected_forward,
        1.0e-12
    );
}

TEST(BondAnalyticsTest, AllowsNegativeForwardRate)
{
    const double expected_forward = -0.02;
    const double start_price = 1.01;
    const double end_price =
        start_price * std::exp(-expected_forward * 2.0);

    EXPECT_NEAR(
        forward_rate(1.0, 3.0, start_price, end_price),
        expected_forward,
        1.0e-12
    );
}

TEST(BondAnalyticsTest, RejectsInvalidForwardMaturities)
{
    EXPECT_THROW(forward_rate(-1.0, 2.0, 1.0, 0.9), std::invalid_argument);
    EXPECT_THROW(forward_rate(2.0, 2.0, 1.0, 0.9), std::invalid_argument);
    EXPECT_THROW(forward_rate(3.0, 2.0, 1.0, 0.9), std::invalid_argument);
    EXPECT_THROW(forward_rate(
        0.0, std::numeric_limits<double>::infinity(), 1.0, 0.9
    ), std::invalid_argument);
}

TEST(BondAnalyticsTest, RejectsInvalidForwardPrices)
{
    EXPECT_THROW(forward_rate(0.0, 1.0, 0.0, 0.9), std::invalid_argument);
    EXPECT_THROW(forward_rate(0.0, 1.0, 1.0, -0.9), std::invalid_argument);
    EXPECT_THROW(forward_rate(
        0.0, 1.0, 1.0, std::numeric_limits<double>::infinity()
    ), std::invalid_argument);
}

TEST(BondAnalyticsTest, CalculatesConstantInstantaneousForwardRate)
{
    const double expected_rate = 0.045;

    const ZeroCouponBondPricer pricer = [expected_rate](double maturity) {
        return std::exp(-expected_rate * maturity);
    };

    EXPECT_NEAR(
        instantaneous_forward_rate(2.0, pricer),
        expected_rate,
        1.0e-9
    );
}

TEST(BondAnalyticsTest, CalculatesInstantaneousForwardRateAtZero)
{
    const double expected_rate = 0.03;

    const ZeroCouponBondPricer pricer = [expected_rate](double maturity) {
        return std::exp(-expected_rate * maturity);
    };

    EXPECT_NEAR(
        instantaneous_forward_rate(0.0, pricer),
        expected_rate,
        1.0e-9
    );
}

TEST(BondAnalyticsTest, CalculatesTimeVaryingInstantaneousForwardRate)
{
    const double a = 0.02;
    const double b = 0.003;
    const double maturity = 2.0;

    // P(0,T) = exp(-aT - bT^2)
    // f(0,T) = a + 2bT.
    const ZeroCouponBondPricer pricer = [a, b](double t) {
        return std::exp(-a * t - b * t * t);
    };

    const double expected_rate = a + 2.0 * b * maturity;

    EXPECT_NEAR(
        instantaneous_forward_rate(maturity, pricer, 1.0e-4),
        expected_rate,
        1.0e-9
    );
}

TEST(BondAnalyticsTest, CalculatesInstantaneousRateNearZero)
{
    const double a = 0.025;
    const double b = 0.004;
    const double maturity = 1.0e-6;
    const double step = 1.0e-4;

    const ZeroCouponBondPricer pricer = [a, b](double t) {
        return std::exp(-a * t - b * t * t);
    };

    const double expected_rate = a + 2.0 * b * maturity;

    EXPECT_NEAR(
        instantaneous_forward_rate(maturity, pricer, step),
        expected_rate,
        1.0e-9
    );
}

TEST(BondAnalyticsTest, RejectsEmptyBondPricer)
{
    const ZeroCouponBondPricer pricer;

    EXPECT_THROW(
        instantaneous_forward_rate(1.0, pricer),
        std::invalid_argument
    );
}

TEST(BondAnalyticsTest, RejectsInvalidInstantaneousRateInputs)
{
    const ZeroCouponBondPricer pricer = [](double t) {
        return std::exp(-0.05 * t);
    };

    EXPECT_THROW(
        instantaneous_forward_rate(-1.0, pricer),
        std::invalid_argument
    );

    EXPECT_THROW(
        instantaneous_forward_rate(
            std::numeric_limits<double>::infinity(), pricer
        ),
        std::invalid_argument
    );

    EXPECT_THROW(
        instantaneous_forward_rate(1.0, pricer, 0.0),
        std::invalid_argument
    );

    EXPECT_THROW(
        instantaneous_forward_rate(1.0, pricer, -1.0e-5),
        std::invalid_argument
    );

    EXPECT_THROW(
        instantaneous_forward_rate(
            1.0, pricer, std::numeric_limits<double>::infinity()
        ),
        std::invalid_argument
    );
}

TEST(BondAnalyticsTest, RejectsInvalidPricesReturnedByPricer)
{
    const ZeroCouponBondPricer zero_pricer = [](double) {
        return 0.0;
    };

    const ZeroCouponBondPricer negative_pricer = [](double) {
        return -1.0;
    };

    const ZeroCouponBondPricer infinite_pricer = [](double) {
        return std::numeric_limits<double>::infinity();
    };

    EXPECT_THROW(
        instantaneous_forward_rate(1.0, zero_pricer),
        std::invalid_argument
    );

    EXPECT_THROW(
        instantaneous_forward_rate(1.0, negative_pricer),
        std::invalid_argument
    );

    EXPECT_THROW(
        instantaneous_forward_rate(1.0, infinite_pricer),
        std::invalid_argument
    );
}

} // namespace
} // namespace quant
