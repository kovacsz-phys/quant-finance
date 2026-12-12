#include "quant/swaption_volatility_curve_vomma.hpp"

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

} // namespace

TEST(SwaptionVolatilityCurveVommaTest, ReturnsFiniteResults)
{
    const auto result = swaption_volatility_curve_vomma(
        make_yield_curve(), make_volatility_curve(), make_quote());

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.parallel_vomma));
    ASSERT_EQ(result.key_rate_vommas.size(), 5U);

    for (double value : result.key_rate_vommas) {
        EXPECT_TRUE(std::isfinite(value));
    }
}

TEST(SwaptionVolatilityCurveVommaTest, ParallelVommaMatchesDirectDifference)
{
    const auto yield_curve = make_yield_curve();
    const auto volatility_curve = make_volatility_curve();
    const auto quote = make_quote();

    SwaptionVolatilityCurveVommaOptions options;
    options.volatility_bump_size = 1.0e-4;

    const auto result = swaption_volatility_curve_vomma(
        yield_curve, volatility_curve, quote, options);

    auto up_curve = volatility_curve;
    auto down_curve = volatility_curve;

    for (double& value : up_curve.volatilities) {
        value += options.volatility_bump_size;
    }
    for (double& value : down_curve.volatilities) {
        value -= options.volatility_bump_size;
    }

    auto up_quote = quote;
    auto down_quote = quote;

    const auto interpolate = [](const SwaptionVolatilityCurve& curve) {
        return curve.volatilities[1] +
               0.5 * (curve.volatilities[2] -
                      curve.volatilities[1]);
    };

    up_quote.volatility = interpolate(up_curve);
    down_quote.volatility = interpolate(down_curve);

    const double price_up =
        price_swaption_from_curve(yield_curve, up_quote);
    const double price_down =
        price_swaption_from_curve(yield_curve, down_quote);

    const double expected =
        (price_up - 2.0 * result.price + price_down) /
        (result.price * options.volatility_bump_size *
         options.volatility_bump_size);

    EXPECT_NEAR(result.parallel_vomma, expected, 1.0e-5);
}

TEST(SwaptionVolatilityCurveVommaTest, KeyRateVommaMatchesDirectDifference)
{
    const auto yield_curve = make_yield_curve();
    const auto volatility_curve = make_volatility_curve();
    const auto quote = make_quote();

    const auto result = swaption_volatility_curve_vomma(
        yield_curve, volatility_curve, quote);

    constexpr double bump = 1.0e-4;

    // Expiry 1.5 lies halfway between nodes 1.0 and 2.0.
    // Bumping either node by h changes expiry volatility by h/2.
    auto up_curve = volatility_curve;
    auto down_curve = volatility_curve;
    up_curve.volatilities[1] += bump;
    down_curve.volatilities[1] -= bump;

    auto up_quote = quote;
    auto down_quote = quote;
    up_quote.volatility = 0.5 * (
        up_curve.volatilities[1] + up_curve.volatilities[2]);
    down_quote.volatility = 0.5 * (
        down_curve.volatilities[1] + down_curve.volatilities[2]);

    const double price_up =
        price_swaption_from_curve(yield_curve, up_quote);
    const double price_down =
        price_swaption_from_curve(yield_curve, down_quote);

    const double expected =
        (price_up - 2.0 * result.price + price_down) /
        (result.price * bump * bump);

    EXPECT_NEAR(result.key_rate_vommas[1], expected, 1.0e-5);
}

TEST(SwaptionVolatilityCurveVommaTest, PreservesOriginalNodeOrder)
{
    auto volatility_curve = make_volatility_curve();

    const auto sorted_result = swaption_volatility_curve_vomma(
        make_yield_curve(), volatility_curve, make_quote());

    const std::vector<std::size_t> permutation = {3, 0, 4, 1, 2};

    SwaptionVolatilityCurve shuffled;
    for (std::size_t index : permutation) {
        shuffled.maturities.push_back(
            volatility_curve.maturities[index]);
        shuffled.volatilities.push_back(
            volatility_curve.volatilities[index]);
    }

    const auto shuffled_result = swaption_volatility_curve_vomma(
        make_yield_curve(), shuffled, make_quote());

    ASSERT_EQ(shuffled_result.key_rate_vommas.size(), permutation.size());

    for (std::size_t i = 0; i < permutation.size(); ++i) {
        EXPECT_NEAR(
            shuffled_result.key_rate_vommas[i],
            sorted_result.key_rate_vommas[permutation[i]],
            1.0e-8);
    }

    EXPECT_NEAR(
        shuffled_result.parallel_vomma,
        sorted_result.parallel_vomma,
        1.0e-8);
}

TEST(SwaptionVolatilityCurveVommaTest, SupportsNormalVolatility)
{
    const auto result = swaption_volatility_curve_vomma(
        make_yield_curve(), make_volatility_curve(),
        make_quote(SwaptionVolatilityType::Normal));

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.parallel_vomma));
}

TEST(SwaptionVolatilityCurveVommaTest, SupportsReceiverSwaptions)
{
    const auto result = swaption_volatility_curve_vomma(
        make_yield_curve(), make_volatility_curve(),
        make_quote(SwaptionVolatilityType::Lognormal,
                   SwaptionType::Receiver));

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.parallel_vomma));
}

TEST(SwaptionVolatilityCurveVommaTest, SupportsCustomBump)
{
    SwaptionVolatilityCurveVommaOptions options;
    options.volatility_bump_size = 5.0e-5;

    const auto result = swaption_volatility_curve_vomma(
        make_yield_curve(), make_volatility_curve(),
        make_quote(), options);

    EXPECT_TRUE(std::isfinite(result.parallel_vomma));
}

TEST(SwaptionVolatilityCurveVommaTest, RejectsZeroBump)
{
    SwaptionVolatilityCurveVommaOptions options;
    options.volatility_bump_size = 0.0;

    EXPECT_THROW(
        swaption_volatility_curve_vomma(
            make_yield_curve(), make_volatility_curve(),
            make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveVommaTest, RejectsNonFiniteBump)
{
    SwaptionVolatilityCurveVommaOptions options;
    options.volatility_bump_size =
        std::numeric_limits<double>::infinity();

    EXPECT_THROW(
        swaption_volatility_curve_vomma(
            make_yield_curve(), make_volatility_curve(),
            make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveVommaTest, RejectsBumpNotSmallerThanEveryNode)
{
    auto volatility_curve = make_volatility_curve();
    volatility_curve.volatilities[0] = 5.0e-5;

    EXPECT_THROW(
        swaption_volatility_curve_vomma(
            make_yield_curve(), volatility_curve, make_quote()),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveVommaTest, RejectsMismatchedCurveSizes)
{
    auto volatility_curve = make_volatility_curve();
    volatility_curve.volatilities.pop_back();

    EXPECT_THROW(
        swaption_volatility_curve_vomma(
            make_yield_curve(), volatility_curve, make_quote()),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveVommaTest, RejectsDuplicateMaturities)
{
    auto volatility_curve = make_volatility_curve();
    volatility_curve.maturities[2] = volatility_curve.maturities[1];

    EXPECT_THROW(
        swaption_volatility_curve_vomma(
            make_yield_curve(), volatility_curve, make_quote()),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveVommaTest, RejectsNonPositiveVolatility)
{
    auto volatility_curve = make_volatility_curve();
    volatility_curve.volatilities[2] = 0.0;

    EXPECT_THROW(
        swaption_volatility_curve_vomma(
            make_yield_curve(), volatility_curve, make_quote()),
        std::invalid_argument);
}

} // namespace quant
