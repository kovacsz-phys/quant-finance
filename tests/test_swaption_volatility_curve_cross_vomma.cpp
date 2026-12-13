#include "quant/swaption_volatility_curve_cross_vomma.hpp"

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

double price_with_vols(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& curve,
    const SwaptionCurveRiskQuote& quote)
{
    auto adjusted_quote = quote;
    adjusted_quote.volatility =
        0.5 * (curve.volatilities[1] + curve.volatilities[2]);

    return price_swaption_from_curve(yield_curve, adjusted_quote);
}

} // namespace

TEST(SwaptionVolatilityCurveCrossVommaTest, ReturnsFiniteSymmetricMatrix)
{
    const auto result = swaption_volatility_curve_cross_vomma(
        make_yield_curve(), make_volatility_curve(), make_quote());

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.parallel_vomma));

    ASSERT_EQ(result.cross_vommas.size(), 5U);

    for (const auto& row : result.cross_vommas) {
        ASSERT_EQ(row.size(), 5U);
        for (double value : row) {
            EXPECT_TRUE(std::isfinite(value));
        }
    }

    for (std::size_t i = 0; i < 5; ++i) {
        for (std::size_t j = 0; j < 5; ++j) {
            EXPECT_DOUBLE_EQ(
                result.cross_vommas[i][j],
                result.cross_vommas[j][i]);
        }
    }
}

TEST(SwaptionVolatilityCurveCrossVommaTest,
     MixedVommaMatchesDirectFourPointDifference)
{
    const auto yield_curve = make_yield_curve();
    const auto curve = make_volatility_curve();
    const auto quote = make_quote();

    SwaptionVolatilityCurveCrossVommaOptions options;
    options.volatility_bump_size = 1.0e-4;

    const auto result = swaption_volatility_curve_cross_vomma(
        yield_curve, curve, quote, options);

    constexpr std::size_t first = 1;
    constexpr std::size_t second = 2;
    const double h = options.volatility_bump_size;

    auto pp = curve;
    auto pm = curve;
    auto mp = curve;
    auto mm = curve;

    pp.volatilities[first] += h;
    pp.volatilities[second] += h;

    pm.volatilities[first] += h;
    pm.volatilities[second] -= h;

    mp.volatilities[first] -= h;
    mp.volatilities[second] += h;

    mm.volatilities[first] -= h;
    mm.volatilities[second] -= h;

    const double expected =
        (price_with_vols(yield_curve, pp, quote) -
         price_with_vols(yield_curve, pm, quote) -
         price_with_vols(yield_curve, mp, quote) +
         price_with_vols(yield_curve, mm, quote)) /
        (4.0 * h * h * result.price);

    EXPECT_NEAR(
        result.cross_vommas[first][second],
        expected,
        1.0e-5);
}

TEST(SwaptionVolatilityCurveCrossVommaTest,
     ParallelVommaEqualsSumOfHessianEntries)
{
    const auto result = swaption_volatility_curve_cross_vomma(
        make_yield_curve(), make_volatility_curve(), make_quote());

    double sum = 0.0;

    for (const auto& row : result.cross_vommas) {
        for (double value : row) {
            sum += value;
        }
    }

    EXPECT_NEAR(result.parallel_vomma, sum, 1.0e-8);
}

TEST(SwaptionVolatilityCurveCrossVommaTest,
     ParallelVommaMatchesDirectParallelBump)
{
    const auto yield_curve = make_yield_curve();
    const auto curve = make_volatility_curve();
    const auto quote = make_quote();

    SwaptionVolatilityCurveCrossVommaOptions options;
    options.volatility_bump_size = 1.0e-4;

    const auto result = swaption_volatility_curve_cross_vomma(
        yield_curve, curve, quote, options);

    const double h = options.volatility_bump_size;

    auto up = curve;
    auto down = curve;

    for (double& volatility : up.volatilities) {
        volatility += h;
    }

    for (double& volatility : down.volatilities) {
        volatility -= h;
    }

    const double price_up =
        price_with_vols(yield_curve, up, quote);

    const double price_down =
        price_with_vols(yield_curve, down, quote);

    const double expected =
        (price_up - 2.0 * result.price + price_down) /
        (h * h * result.price);

    EXPECT_NEAR(result.parallel_vomma, expected, 1.0e-5);
}

TEST(SwaptionVolatilityCurveCrossVommaTest,
     DiagonalMatchesKeyRateVomma)
{
    const auto curve = make_volatility_curve();
    const auto quote = make_quote();

    const auto cross_result = swaption_volatility_curve_cross_vomma(
        make_yield_curve(), curve, quote);

    const auto key_rate_result = swaption_volatility_curve_vomma(
        make_yield_curve(), curve, quote);

    ASSERT_EQ(cross_result.cross_vommas.size(), 5U);

    for (std::size_t i = 0; i < 5; ++i) {
        EXPECT_NEAR(
            cross_result.cross_vommas[i][i],
            key_rate_result.key_rate_vommas[i],
            1.0e-8);
    }
}

TEST(SwaptionVolatilityCurveCrossVommaTest,
     PreservesOriginalNodeOrder)
{
    const auto yield_curve = make_yield_curve();
    const auto original = make_volatility_curve();
    const auto quote = make_quote();

    const auto original_result =
        swaption_volatility_curve_cross_vomma(
            yield_curve, original, quote);

    const std::vector<std::size_t> permutation = {3, 0, 4, 1, 2};

    SwaptionVolatilityCurve shuffled;
    for (std::size_t index : permutation) {
        shuffled.maturities.push_back(original.maturities[index]);
        shuffled.volatilities.push_back(original.volatilities[index]);
    }

    const auto shuffled_result =
        swaption_volatility_curve_cross_vomma(
            yield_curve, shuffled, quote);

    ASSERT_EQ(shuffled_result.cross_vommas.size(), permutation.size());

    for (std::size_t i = 0; i < permutation.size(); ++i) {
        for (std::size_t j = 0; j < permutation.size(); ++j) {
            EXPECT_NEAR(
                shuffled_result.cross_vommas[i][j],
                original_result.cross_vommas[permutation[i]]
                                            [permutation[j]],
                1.0e-8);
        }
    }

    EXPECT_NEAR(
        shuffled_result.parallel_vomma,
        original_result.parallel_vomma,
        1.0e-8);
}

TEST(SwaptionVolatilityCurveCrossVommaTest, SupportsNormalVolatility)
{
    const auto result = swaption_volatility_curve_cross_vomma(
        make_yield_curve(), make_volatility_curve(),
        make_quote(SwaptionVolatilityType::Normal));

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.parallel_vomma));
}

TEST(SwaptionVolatilityCurveCrossVommaTest, SupportsReceiverSwaptions)
{
    const auto result = swaption_volatility_curve_cross_vomma(
        make_yield_curve(), make_volatility_curve(),
        make_quote(SwaptionVolatilityType::Lognormal,
                   SwaptionType::Receiver));

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.parallel_vomma));
}

TEST(SwaptionVolatilityCurveCrossVommaTest, SupportsCustomBump)
{
    SwaptionVolatilityCurveCrossVommaOptions options;
    options.volatility_bump_size = 5.0e-5;

    const auto result = swaption_volatility_curve_cross_vomma(
        make_yield_curve(), make_volatility_curve(),
        make_quote(), options);

    EXPECT_TRUE(std::isfinite(result.parallel_vomma));
}

TEST(SwaptionVolatilityCurveCrossVommaTest, RejectsZeroBump)
{
    SwaptionVolatilityCurveCrossVommaOptions options;
    options.volatility_bump_size = 0.0;

    EXPECT_THROW(
        swaption_volatility_curve_cross_vomma(
            make_yield_curve(), make_volatility_curve(),
            make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveCrossVommaTest, RejectsNonFiniteBump)
{
    SwaptionVolatilityCurveCrossVommaOptions options;
    options.volatility_bump_size =
        std::numeric_limits<double>::infinity();

    EXPECT_THROW(
        swaption_volatility_curve_cross_vomma(
            make_yield_curve(), make_volatility_curve(),
            make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveCrossVommaTest,
     RejectsBumpNotSmallerThanEveryNode)
{
    auto curve = make_volatility_curve();
    curve.volatilities[0] = 5.0e-5;

    EXPECT_THROW(
        swaption_volatility_curve_cross_vomma(
            make_yield_curve(), curve, make_quote()),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveCrossVommaTest, RejectsMismatchedCurveSizes)
{
    auto curve = make_volatility_curve();
    curve.volatilities.pop_back();

    EXPECT_THROW(
        swaption_volatility_curve_cross_vomma(
            make_yield_curve(), curve, make_quote()),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveCrossVommaTest, RejectsDuplicateMaturities)
{
    auto curve = make_volatility_curve();
    curve.maturities[2] = curve.maturities[1];

    EXPECT_THROW(
        swaption_volatility_curve_cross_vomma(
            make_yield_curve(), curve, make_quote()),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveCrossVommaTest, RejectsNonPositiveVolatility)
{
    auto curve = make_volatility_curve();
    curve.volatilities[2] = 0.0;

    EXPECT_THROW(
        swaption_volatility_curve_cross_vomma(
            make_yield_curve(), curve, make_quote()),
        std::invalid_argument);
}

} // namespace quant
