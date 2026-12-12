#include "quant/swaption_curve_cross_vanna.hpp"

#include <gtest/gtest.h>
#include <algorithm>

#include <cmath>
#include <stdexcept>

namespace {

quant::ZeroCouponYieldCurve make_curve()
{
    return {{3.0, 1.0, 5.0, 2.0},
            {0.034, 0.030, 0.035, 0.032}};
}

quant::SwaptionCurveRiskQuote make_quote(
    quant::SwaptionType type = quant::SwaptionType::Payer,
    quant::SwaptionVolatilityType volatility_type =
        quant::SwaptionVolatilityType::Lognormal)
{
    return {1.0,
            {2.0, 3.0, 4.0, 5.0},
            0.040,
            1'000'000.0,
            type,
            volatility_type == quant::SwaptionVolatilityType::Lognormal
                ? 0.20 : 0.008,
            volatility_type};
}

} // namespace

TEST(SwaptionCurveCrossVannaTest, CalculatesFiniteKeyRateAndParallelValues)
{
    const auto curve = make_curve();
    const auto result =
        quant::swaption_curve_cross_vanna(curve, make_quote());

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.parallel_cross_vanna));
    ASSERT_EQ(result.key_rate_cross_vannas.size(),
              curve.maturities.size());

    for (double value : result.key_rate_cross_vannas) {
        EXPECT_TRUE(std::isfinite(value));
    }
}

TEST(SwaptionCurveCrossVannaTest, MatchesDirectKeyRateMixedDifference)
{
    const auto curve = make_curve();
    const auto quote = make_quote();

    quant::SwaptionCurveCrossVannaOptions options;
    options.curve_bump_size = 1.0e-4;
    options.volatility_bump_size = 1.0e-4;

    const auto result =
        quant::swaption_curve_cross_vanna(curve, quote, options);

    auto curve_up = curve;
    auto curve_down = curve;

    // The 1Y node is at original index 1.
    curve_up.continuously_compounded_yields[1] +=
        options.curve_bump_size;
    curve_down.continuously_compounded_yields[1] -=
        options.curve_bump_size;

    auto vol_up = quote;
    auto vol_down = quote;
    vol_up.volatility += options.volatility_bump_size;
    vol_down.volatility -= options.volatility_bump_size;

    const double expected =
        (quant::price_swaption_from_curve(curve_up, vol_up)
         - quant::price_swaption_from_curve(curve_up, vol_down)
         - quant::price_swaption_from_curve(curve_down, vol_up)
         + quant::price_swaption_from_curve(curve_down, vol_down)) /
        (4.0 * result.price *
         options.curve_bump_size *
         options.volatility_bump_size);

    EXPECT_NEAR(result.key_rate_cross_vannas[1],
                expected, 1.0e-8);
}

TEST(SwaptionCurveCrossVannaTest, MatchesDirectParallelMixedDifference)
{
    const auto curve = make_curve();
    const auto quote = make_quote();

    quant::SwaptionCurveCrossVannaOptions options;
    const auto result =
        quant::swaption_curve_cross_vanna(curve, quote, options);

    auto curve_up = curve;
    auto curve_down = curve;

    for (std::size_t i = 0; i < curve.maturities.size(); ++i) {
        curve_up.continuously_compounded_yields[i] +=
            options.curve_bump_size;
        curve_down.continuously_compounded_yields[i] -=
            options.curve_bump_size;
    }

    auto vol_up = quote;
    auto vol_down = quote;
    vol_up.volatility += options.volatility_bump_size;
    vol_down.volatility -= options.volatility_bump_size;

    const double expected =
        (quant::price_swaption_from_curve(curve_up, vol_up)
         - quant::price_swaption_from_curve(curve_up, vol_down)
         - quant::price_swaption_from_curve(curve_down, vol_up)
         + quant::price_swaption_from_curve(curve_down, vol_down)) /
        (4.0 * result.price *
         options.curve_bump_size *
         options.volatility_bump_size);

    EXPECT_NEAR(result.parallel_cross_vanna, expected, 1.0e-8);
}

TEST(SwaptionCurveCrossVannaTest, SupportsBlackAndBachelierVolatility)
{
    for (const auto volatility_type :
         {quant::SwaptionVolatilityType::Lognormal,
          quant::SwaptionVolatilityType::Normal}) {
        const auto result = quant::swaption_curve_cross_vanna(
            make_curve(),
            make_quote(quant::SwaptionType::Payer, volatility_type));

        EXPECT_GT(result.price, 0.0);
        EXPECT_TRUE(std::isfinite(result.parallel_cross_vanna));
        EXPECT_EQ(result.key_rate_cross_vannas.size(),
                  make_curve().maturities.size());
    }
}

TEST(SwaptionCurveCrossVannaTest, SupportsReceiverSwaptions)
{
    const auto result = quant::swaption_curve_cross_vanna(
        make_curve(), make_quote(quant::SwaptionType::Receiver));

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.parallel_cross_vanna));
}

TEST(SwaptionCurveCrossVannaTest, RejectsInvalidCurveBump)
{
    quant::SwaptionCurveCrossVannaOptions options;
    options.curve_bump_size = 0.0;

    EXPECT_THROW(
        quant::swaption_curve_cross_vanna(
            make_curve(), make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionCurveCrossVannaTest, RejectsInvalidVolatilityBump)
{
    quant::SwaptionCurveCrossVannaOptions options;
    options.volatility_bump_size = -1.0e-4;

    EXPECT_THROW(
        quant::swaption_curve_cross_vanna(
            make_curve(), make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionCurveCrossVannaTest, RejectsVolatilityBumpAtOrAboveQuote)
{
    auto quote = make_quote();
    quote.volatility = 1.0e-4;

    quant::SwaptionCurveCrossVannaOptions options;
    options.volatility_bump_size = 1.0e-4;

    EXPECT_THROW(
        quant::swaption_curve_cross_vanna(
            make_curve(), quote, options),
        std::invalid_argument);
}

TEST(SwaptionCurveCrossVannaTest, RejectsZeroVolatilityQuote)
{
    auto quote = make_quote();
    quote.fixed_rate = 1.0;
    quote.volatility = 0.0;

    EXPECT_THROW(
        quant::swaption_curve_cross_vanna(
            make_curve(), quote),
        std::invalid_argument);
}

TEST(SwaptionCurveCrossVannaTest, PreservesOriginalCurveNodeOrder)
{
    const auto curve = make_curve();
    const auto quote = make_quote();
    const auto result =
        quant::swaption_curve_cross_vanna(curve, quote);

    // The curve is ordered 3Y, 1Y, 5Y, 2Y. Check the
    // 1Y key-rate cross-vanna at original index 1.
    auto up = curve;
    auto down = curve;
    constexpr double hy = 1.0e-4;
    constexpr double hs = 1.0e-4;

    up.continuously_compounded_yields[1] += hy;
    down.continuously_compounded_yields[1] -= hy;

    auto vol_up = quote;
    auto vol_down = quote;
    vol_up.volatility += hs;
    vol_down.volatility -= hs;

    const double expected =
        (quant::price_swaption_from_curve(up, vol_up)
         - quant::price_swaption_from_curve(up, vol_down)
         - quant::price_swaption_from_curve(down, vol_up)
         + quant::price_swaption_from_curve(down, vol_down)) /
        (4.0 * result.price * hy * hs);

    EXPECT_NEAR(result.key_rate_cross_vannas[1],
                expected, 1.0e-8);
}

TEST(SwaptionCurveCrossVannaTest, KeyRateValuesReproduceParallelCrossVanna)
{
    const auto result =
        quant::swaption_curve_cross_vanna(make_curve(), make_quote());

    double key_rate_sum = 0.0;

    for (double value : result.key_rate_cross_vannas) {
        key_rate_sum += value;
    }

    const double tolerance =
        1.0e-4 *
        std::max(1.0, std::abs(result.parallel_cross_vanna));

    EXPECT_NEAR(key_rate_sum,
                result.parallel_cross_vanna,
                tolerance);
}
