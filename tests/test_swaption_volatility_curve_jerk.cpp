#include "quant/swaption_volatility_curve_jerk.hpp"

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

double direct_jerk(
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

    const double m3 = shifted_price(-3.0 * bump);
    const double m2 = shifted_price(-2.0 * bump);
    const double m1 = shifted_price(-bump);
    const double p1 = shifted_price(bump);
    const double p2 = shifted_price(2.0 * bump);
    const double p3 = shifted_price(3.0 * bump);

    const long double numerator =
        static_cast<long double>(m3) -
        6.0L * static_cast<long double>(m2) +
        15.0L * static_cast<long double>(m1) -
        20.0L * static_cast<long double>(base_price) +
        15.0L * static_cast<long double>(p1) -
        6.0L * static_cast<long double>(p2) +
        static_cast<long double>(p3);

    const long double h = static_cast<long double>(bump);
    const long double h2 = h * h;
    const long double denominator =
        static_cast<long double>(base_price) *
        h2 * h2 * h2;

    return static_cast<double>(numerator / denominator);
}

} // namespace

TEST(SwaptionVolatilityCurveJerkTest, ReturnsFiniteResults)
{
    const auto result = swaption_volatility_curve_jerk(
        make_yield_curve(), make_volatility_curve(), make_quote());

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.parallel_jerk));
    ASSERT_EQ(result.key_rate_jerks.size(), 5U);

    for (double value : result.key_rate_jerks) {
        EXPECT_TRUE(std::isfinite(value));
    }
}

TEST(SwaptionVolatilityCurveJerkTest, ParallelJerkMatchesDirectDifference)
{
    const auto yield_curve = make_yield_curve();
    const auto curve = make_volatility_curve();
    const auto quote = make_quote();

    SwaptionVolatilityCurveJerkOptions options;
    options.volatility_bump_size = 1.0e-2;

    const auto result = swaption_volatility_curve_jerk(
        yield_curve, curve, quote, options);

    const std::vector<double> weights(5, 1.0);
    const double expected = direct_jerk(
        yield_curve, curve, quote, weights,
        options.volatility_bump_size, result.price);

    EXPECT_NEAR(result.parallel_jerk, expected, 1.0e-8);
}

TEST(SwaptionVolatilityCurveJerkTest, KeyRateJerkMatchesDirectDifference)
{
    const auto yield_curve = make_yield_curve();
    const auto curve = make_volatility_curve();
    const auto quote = make_quote();

    SwaptionVolatilityCurveJerkOptions options;
    options.volatility_bump_size = 1.0e-2;

    const auto result = swaption_volatility_curve_jerk(
        yield_curve, curve, quote, options);

    std::vector<double> weights(5, 0.0);
    weights[1] = 1.0;

    const double expected = direct_jerk(
        yield_curve, curve, quote, weights,
        options.volatility_bump_size, result.price);

    EXPECT_NEAR(result.key_rate_jerks[1], expected, 1.0e-8);
}

TEST(SwaptionVolatilityCurveJerkTest, PreservesOriginalNodeOrder)
{
    const auto curve = make_volatility_curve();

    const auto original = swaption_volatility_curve_jerk(
        make_yield_curve(), curve, make_quote());

    const std::vector<std::size_t> permutation = {3, 0, 4, 1, 2};

    SwaptionVolatilityCurve shuffled;

    for (std::size_t index : permutation) {
        shuffled.maturities.push_back(curve.maturities[index]);
        shuffled.volatilities.push_back(curve.volatilities[index]);
    }

    const auto result = swaption_volatility_curve_jerk(
        make_yield_curve(), shuffled, make_quote());

    for (std::size_t i = 0; i < permutation.size(); ++i) {
        EXPECT_NEAR(
            result.key_rate_jerks[i],
            original.key_rate_jerks[permutation[i]],
            1.0e-8);
    }
}

TEST(SwaptionVolatilityCurveJerkTest, SupportsNormalVolatility)
{
    const auto result = swaption_volatility_curve_jerk(
        make_yield_curve(), make_volatility_curve(),
        make_quote(SwaptionVolatilityType::Normal));

    EXPECT_TRUE(std::isfinite(result.parallel_jerk));
}

TEST(SwaptionVolatilityCurveJerkTest, SupportsReceiverSwaptions)
{
    const auto result = swaption_volatility_curve_jerk(
        make_yield_curve(), make_volatility_curve(),
        make_quote(SwaptionVolatilityType::Lognormal,
                   SwaptionType::Receiver));

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.parallel_jerk));
}

TEST(SwaptionVolatilityCurveJerkTest, SupportsCustomBump)
{
    SwaptionVolatilityCurveJerkOptions options;
    options.volatility_bump_size = 5.0e-3;

    const auto result = swaption_volatility_curve_jerk(
        make_yield_curve(), make_volatility_curve(),
        make_quote(), options);

    EXPECT_TRUE(std::isfinite(result.parallel_jerk));
}

TEST(SwaptionVolatilityCurveJerkTest, RejectsZeroBump)
{
    SwaptionVolatilityCurveJerkOptions options;
    options.volatility_bump_size = 0.0;

    EXPECT_THROW(
        swaption_volatility_curve_jerk(
            make_yield_curve(), make_volatility_curve(),
            make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveJerkTest, RejectsNonFiniteBump)
{
    SwaptionVolatilityCurveJerkOptions options;
    options.volatility_bump_size =
        std::numeric_limits<double>::infinity();

    EXPECT_THROW(
        swaption_volatility_curve_jerk(
            make_yield_curve(), make_volatility_curve(),
            make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveJerkTest, RejectsBumpTooLarge)
{
    SwaptionVolatilityCurveJerkOptions options;
    options.volatility_bump_size = 0.061;

    EXPECT_THROW(
        swaption_volatility_curve_jerk(
            make_yield_curve(), make_volatility_curve(),
            make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveJerkTest, RejectsMismatchedCurveSizes)
{
    auto curve = make_volatility_curve();
    curve.volatilities.pop_back();

    EXPECT_THROW(
        swaption_volatility_curve_jerk(
            make_yield_curve(), curve, make_quote()),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveJerkTest, RejectsDuplicateMaturities)
{
    auto curve = make_volatility_curve();
    curve.maturities[2] = curve.maturities[1];

    EXPECT_THROW(
        swaption_volatility_curve_jerk(
            make_yield_curve(), curve, make_quote()),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveJerkTest, RejectsNonPositiveVolatility)
{
    auto curve = make_volatility_curve();
    curve.volatilities[2] = 0.0;

    EXPECT_THROW(
        swaption_volatility_curve_jerk(
            make_yield_curve(), curve, make_quote()),
        std::invalid_argument);
}

} // namespace quant
