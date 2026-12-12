#include "quant/swaption_curve_risk.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>
#include <vector>

namespace {

quant::ZeroCouponYieldCurve make_curve()
{
    return {
        {1.0, 2.0, 3.0, 5.0},
        {0.030, 0.032, 0.034, 0.035}
    };
}

quant::SwaptionCurveRiskQuote make_quote(
    quant::SwaptionType type = quant::SwaptionType::Payer)
{
    return {
        1.0,
        {2.0, 3.0, 4.0, 5.0},
        0.040,
        1'000'000.0,
        type,
        0.20,
        quant::SwaptionVolatilityType::Lognormal
    };
}

} // namespace

TEST(SwaptionCurveRiskTest, InterpolatesZeroRatesAndDiscountFactors)
{
    const auto curve = make_curve();

    EXPECT_NEAR(
        quant::discount_factor_from_curve(curve, 0.0),
        1.0, 1.0e-12);

    EXPECT_NEAR(
        quant::discount_factor_from_curve(curve, 2.5),
        std::exp(-0.033 * 2.5), 1.0e-12);

    EXPECT_NEAR(
        quant::discount_factor_from_curve(curve, 6.0),
        std::exp(-0.035 * 6.0), 1.0e-12);
}

TEST(SwaptionCurveRiskTest, SupportsUnsortedCurveNodes)
{
    auto curve = make_curve();

    const auto expected =
        quant::discount_factor_from_curve(curve, 2.5);

    std::swap(curve.maturities[0], curve.maturities[3]);
    std::swap(curve.continuously_compounded_yields[0],
              curve.continuously_compounded_yields[3]);

    EXPECT_NEAR(
        quant::discount_factor_from_curve(curve, 2.5),
        expected, 1.0e-12);
}

TEST(SwaptionCurveRiskTest, CalculatesPositiveFiniteBlackPrices)
{
    const auto curve = make_curve();
    const auto quote = make_quote();

    const double price =
        quant::price_swaption_from_curve(curve, quote);

    EXPECT_TRUE(std::isfinite(price));
    EXPECT_GT(price, 0.0);
}

TEST(SwaptionCurveRiskTest, SatisfiesPayerReceiverParity)
{
    const auto curve = make_curve();

    const auto payer = make_quote(quant::SwaptionType::Payer);
    const auto receiver = make_quote(quant::SwaptionType::Receiver);

    const double payer_price =
        quant::price_swaption_from_curve(curve, payer);
    const double receiver_price =
        quant::price_swaption_from_curve(curve, receiver);

    const double p_expiry =
        quant::discount_factor_from_curve(curve, payer.expiry);
    const double p_final =
        quant::discount_factor_from_curve(
            curve, payer.payment_times.back());

    double annuity = 0.0;
    double previous = payer.expiry;

    for (double t : payer.payment_times) {
        annuity += (t - previous) *
                   quant::discount_factor_from_curve(curve, t);
        previous = t;
    }

    const double forward = (p_expiry - p_final) / annuity;
    const double parity =
        payer.notional * annuity * (forward - payer.fixed_rate);

    EXPECT_NEAR(payer_price - receiver_price, parity, 1.0e-7);
}

TEST(SwaptionCurveRiskTest, SupportsNormalVolatilityAndNegativeRates)
{
    quant::ZeroCouponYieldCurve curve{
        {1.0, 2.0, 3.0, 5.0},
        {-0.015, -0.014, -0.013, -0.012}
    };

    auto quote = make_quote();
    quote.fixed_rate = -0.010;
    quote.volatility = 0.005;
    quote.volatility_type = quant::SwaptionVolatilityType::Normal;

    const double price =
        quant::price_swaption_from_curve(curve, quote);

    EXPECT_TRUE(std::isfinite(price));
    EXPECT_GT(price, 0.0);
}

TEST(SwaptionCurveRiskTest, CalculatesFiniteParallelAndKeyRateRisk)
{
    const auto curve = make_curve();
    const auto quote = make_quote();

    const auto result =
        quant::swaption_curve_risk(curve, quote);

    EXPECT_TRUE(std::isfinite(result.price));
    EXPECT_TRUE(std::isfinite(result.parallel_dv01));
    ASSERT_EQ(result.key_rate_dv01.size(), curve.maturities.size());

    for (double sensitivity : result.key_rate_dv01) {
        EXPECT_TRUE(std::isfinite(sensitivity));
    }
}

TEST(SwaptionCurveRiskTest, KeyRateRiskAggregatesToParallelRisk)
{
    const auto curve = make_curve();
    const auto quote = make_quote();

    const auto result =
        quant::swaption_curve_risk(curve, quote);

    double aggregate = 0.0;
    for (double sensitivity : result.key_rate_dv01) {
        aggregate += sensitivity;
    }

    EXPECT_NEAR(aggregate, result.parallel_dv01,
                1.0e-5 * std::max(1.0, std::abs(result.parallel_dv01)));
}

TEST(SwaptionCurveRiskTest, ReturnsKeyRateRiskInOriginalNodeOrder)
{
    const auto sorted_curve = make_curve();

    auto unsorted_curve = sorted_curve;
    std::swap(unsorted_curve.maturities[0],
              unsorted_curve.maturities[3]);
    std::swap(unsorted_curve.continuously_compounded_yields[0],
              unsorted_curve.continuously_compounded_yields[3]);

    const auto quote = make_quote();

    const auto sorted_result =
        quant::swaption_curve_risk(sorted_curve, quote);
    const auto unsorted_result =
        quant::swaption_curve_risk(unsorted_curve, quote);

    ASSERT_EQ(sorted_result.key_rate_dv01.size(), 4U);
    ASSERT_EQ(unsorted_result.key_rate_dv01.size(), 4U);

    EXPECT_NEAR(unsorted_result.price, sorted_result.price, 1.0e-8);
    EXPECT_NEAR(unsorted_result.parallel_dv01,
                sorted_result.parallel_dv01, 1.0e-8);

    EXPECT_NEAR(unsorted_result.key_rate_dv01[0],
                sorted_result.key_rate_dv01[3], 1.0e-8);
    EXPECT_NEAR(unsorted_result.key_rate_dv01[3],
                sorted_result.key_rate_dv01[0], 1.0e-8);
    EXPECT_NEAR(unsorted_result.key_rate_dv01[1],
                sorted_result.key_rate_dv01[1], 1.0e-8);
    EXPECT_NEAR(unsorted_result.key_rate_dv01[2],
                sorted_result.key_rate_dv01[2], 1.0e-8);
}

TEST(SwaptionCurveRiskTest, HandlesZeroVolatilityAsIntrinsicValue)
{
    const auto curve = make_curve();
    auto quote = make_quote();
    quote.volatility = 0.0;

    const double price =
        quant::price_swaption_from_curve(curve, quote);

    EXPECT_TRUE(std::isfinite(price));
    EXPECT_GE(price, 0.0);
}

TEST(SwaptionCurveRiskTest, RejectsInvalidCurvesAndQuotes)
{
    auto curve = make_curve();
    auto quote = make_quote();

    curve.maturities[1] = curve.maturities[0];

    EXPECT_THROW(
        quant::price_swaption_from_curve(curve, quote),
        std::invalid_argument);

    curve = make_curve();
    quote.payment_times = {2.0, 1.5, 3.0};

    EXPECT_THROW(
        quant::price_swaption_from_curve(curve, quote),
        std::invalid_argument);

    quote = make_quote();
    quote.volatility = -0.1;

    EXPECT_THROW(
        quant::price_swaption_from_curve(curve, quote),
        std::invalid_argument);
}

TEST(SwaptionCurveRiskTest, RejectsBlackPricingWithNonpositiveForward)
{
    quant::ZeroCouponYieldCurve curve{
        {1.0, 2.0, 3.0, 5.0},
        {-0.015, -0.014, -0.013, -0.012}
    };

    const auto quote = make_quote();

    EXPECT_THROW(
        quant::price_swaption_from_curve(curve, quote),
        std::invalid_argument);
}

TEST(SwaptionCurveRiskTest, RejectsInvalidRiskBump)
{
    const auto curve = make_curve();
    const auto quote = make_quote();

    quant::SwaptionCurveRiskOptions options;
    options.bump_size = 0.0;

    EXPECT_THROW(
        quant::swaption_curve_risk(curve, quote, options),
        std::invalid_argument);
}
