#include "quant/swaption_volatility_curve_color.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace quant {
namespace {

ZeroCouponYieldCurve make_yield_curve()
{
    return {
        {0.5, 1.0, 2.0, 5.0, 10.0},
        {0.030, 0.032, 0.035, 0.040, 0.042}
    };
}

SwaptionVolatilityCurve make_volatility_curve()
{
    return {
        {0.5, 1.0, 2.0, 5.0, 10.0},
        {0.18, 0.19, 0.20, 0.21, 0.22}
    };
}

SwaptionCurveRiskQuote make_quote(
    SwaptionVolatilityType volatility_type =
        SwaptionVolatilityType::Lognormal,
    SwaptionType type = SwaptionType::Payer)
{
    return {
        1.5,
        {2.0, 3.0, 4.0, 5.0},
        0.04,
        1'000'000.0,
        type,
        0.20,
        volatility_type
    };
}

double direct_color(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    const std::vector<double>& weights,
    double bump,
    double base_price)
{
    auto shifted_price = [&](double shift) {
        auto shifted = curve;

        for (std::size_t i = 0; i < shifted.volatilities.size(); ++i) {
            shifted.volatilities[i] += shift * weights[i];
        }

        auto shifted_quote = quote;
        shifted_quote.volatility =
            0.5 * (shifted.volatilities[1] +
                   shifted.volatilities[2]);

        return price_swaption_from_curve(yield_curve, shifted_quote);
    };

    const double m2 = shifted_price(-2.0 * bump);
    const double m1 = shifted_price(-bump);
    const double p1 = shifted_price(bump);
    const double p2 = shifted_price(2.0 * bump);

    return (m2 - 4.0 * m1 + 6.0 * base_price -
            4.0 * p1 + p2) /
           (base_price * bump * bump * bump * bump);
}

} // namespace

TEST(SwaptionVolatilityCurveColorTest, ReturnsFiniteResults)
{
    const auto result = swaption_volatility_curve_color(
        make_yield_curve(), make_volatility_curve(), make_quote());

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.parallel_color));
    ASSERT_EQ(result.key_rate_colors.size(), 5U);

    for (double value : result.key_rate_colors) {
        EXPECT_TRUE(std::isfinite(value));
    }
}

TEST(SwaptionVolatilityCurveColorTest, ParallelColorMatchesDirectDifference)
{
    const auto yield_curve = make_yield_curve();
    const auto curve = make_volatility_curve();
    const auto quote = make_quote();

    SwaptionVolatilityCurveColorOptions options;
    options.volatility_bump_size = 1.0e-2;

    const auto result = swaption_volatility_curve_color(
        yield_curve, curve, quote, options);

    const std::vector<double> weights(5, 1.0);
    const double expected = direct_color(
        yield_curve, curve, quote, weights,
        options.volatility_bump_size, result.price);

    EXPECT_NEAR(result.parallel_color, expected, 1.0e-8);
}

TEST(SwaptionVolatilityCurveColorTest, KeyRateColorMatchesDirectDifference)
{
    const auto yield_curve = make_yield_curve();
    const auto curve = make_volatility_curve();
    const auto quote = make_quote();

    SwaptionVolatilityCurveColorOptions options;
    options.volatility_bump_size = 1.0e-2;

    const auto result = swaption_volatility_curve_color(
        yield_curve, curve, quote, options);

    std::vector<double> weights(5, 0.0);
    weights[1] = 1.0;

    const double expected = direct_color(
        yield_curve, curve, quote, weights,
        options.volatility_bump_size, result.price);

    EXPECT_NEAR(result.key_rate_colors[1], expected, 1.0e-8);
}

TEST(SwaptionVolatilityCurveColorTest, PreservesOriginalNodeOrder)
{
    const auto curve = make_volatility_curve();

    const auto original = swaption_volatility_curve_color(
        make_yield_curve(), curve, make_quote());

    const std::vector<std::size_t> permutation = {3, 0, 4, 1, 2};

    SwaptionVolatilityCurve shuffled;

    for (std::size_t index : permutation) {
        shuffled.maturities.push_back(curve.maturities[index]);
        shuffled.volatilities.push_back(curve.volatilities[index]);
    }

    const auto result = swaption_volatility_curve_color(
        make_yield_curve(), shuffled, make_quote());

    for (std::size_t i = 0; i < permutation.size(); ++i) {
        EXPECT_NEAR(
            result.key_rate_colors[i],
            original.key_rate_colors[permutation[i]],
            1.0e-8);
    }
}

TEST(SwaptionVolatilityCurveColorTest, SupportsNormalVolatility)
{
    const auto result = swaption_volatility_curve_color(
        make_yield_curve(), make_volatility_curve(),
        make_quote(SwaptionVolatilityType::Normal));

    EXPECT_TRUE(std::isfinite(result.parallel_color));
}

TEST(SwaptionVolatilityCurveColorTest, SupportsReceiverSwaptions)
{
    const auto result = swaption_volatility_curve_color(
        make_yield_curve(), make_volatility_curve(),
        make_quote(SwaptionVolatilityType::Lognormal,
                   SwaptionType::Receiver));

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.parallel_color));
}

TEST(SwaptionVolatilityCurveColorTest, SupportsCustomBump)
{
    SwaptionVolatilityCurveColorOptions options;
    options.volatility_bump_size = 5.0e-3;

    const auto result = swaption_volatility_curve_color(
        make_yield_curve(), make_volatility_curve(),
        make_quote(), options);

    EXPECT_TRUE(std::isfinite(result.parallel_color));
}

TEST(SwaptionVolatilityCurveColorTest, RejectsZeroBump)
{
    SwaptionVolatilityCurveColorOptions options;
    options.volatility_bump_size = 0.0;

    EXPECT_THROW(
        swaption_volatility_curve_color(
            make_yield_curve(), make_volatility_curve(),
            make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveColorTest, RejectsNonFiniteBump)
{
    SwaptionVolatilityCurveColorOptions options;
    options.volatility_bump_size =
        std::numeric_limits<double>::infinity();

    EXPECT_THROW(
        swaption_volatility_curve_color(
            make_yield_curve(), make_volatility_curve(),
            make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveColorTest, RejectsBumpTooLarge)
{
    SwaptionVolatilityCurveColorOptions options;
    options.volatility_bump_size = 0.10;

    EXPECT_THROW(
        swaption_volatility_curve_color(
            make_yield_curve(), make_volatility_curve(),
            make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveColorTest, RejectsMismatchedCurveSizes)
{
    auto curve = make_volatility_curve();
    curve.volatilities.pop_back();

    EXPECT_THROW(
        swaption_volatility_curve_color(
            make_yield_curve(), curve, make_quote()),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveColorTest, RejectsDuplicateMaturities)
{
    auto curve = make_volatility_curve();
    curve.maturities[2] = curve.maturities[1];

    EXPECT_THROW(
        swaption_volatility_curve_color(
            make_yield_curve(), curve, make_quote()),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveColorTest, RejectsNonPositiveVolatility)
{
    auto curve = make_volatility_curve();
    curve.volatilities[2] = 0.0;

    EXPECT_THROW(
        swaption_volatility_curve_color(
            make_yield_curve(), curve, make_quote()),
        std::invalid_argument);
}

} // namespace quant
