#include "quant/swaption_volatility_curve_cross_ultima.hpp"
#include "quant/swaption_volatility_curve_ultima.hpp"

#include <gtest/gtest.h>

#include <algorithm>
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

    // Expiry 1.5 lies halfway between the 1y and 2y nodes.
    adjusted_quote.volatility =
        0.5 * (curve.volatilities[1] + curve.volatilities[2]);

    return price_swaption_from_curve(yield_curve, adjusted_quote);
}

double direct_parallel_ultima(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    double h,
    double base_price)
{
    auto p2 = curve;
    auto p1 = curve;
    auto m1 = curve;
    auto m2 = curve;

    for (double& volatility : p2.volatilities) {
        volatility += 2.0 * h;
    }
    for (double& volatility : p1.volatilities) {
        volatility += h;
    }
    for (double& volatility : m1.volatilities) {
        volatility -= h;
    }
    for (double& volatility : m2.volatilities) {
        volatility -= 2.0 * h;
    }

    return (
        price_with_vols(yield_curve, p2, quote) -
        2.0 * price_with_vols(yield_curve, p1, quote) +
        2.0 * price_with_vols(yield_curve, m1, quote) -
        price_with_vols(yield_curve, m2, quote)
    ) / (2.0 * base_price * h * h * h);
}

} // namespace

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     ReturnsFiniteSymmetricTensor)
{
    const auto result = swaption_volatility_curve_cross_ultima(
        make_yield_curve(), make_volatility_curve(), make_quote());

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.parallel_ultima));

    ASSERT_EQ(result.cross_ultimas.size(), 5U);

    for (const auto& first_slice : result.cross_ultimas) {
        ASSERT_EQ(first_slice.size(), 5U);

        for (const auto& second_slice : first_slice) {
            ASSERT_EQ(second_slice.size(), 5U);

            for (double value : second_slice) {
                EXPECT_TRUE(std::isfinite(value));
            }
        }
    }

    for (std::size_t i = 0; i < 5; ++i) {
        for (std::size_t j = 0; j < 5; ++j) {
            for (std::size_t k = 0; k < 5; ++k) {
                EXPECT_DOUBLE_EQ(
                    result.cross_ultimas[i][j][k],
                    result.cross_ultimas[i][k][j]);

                EXPECT_DOUBLE_EQ(
                    result.cross_ultimas[i][j][k],
                    result.cross_ultimas[j][i][k]);

                EXPECT_DOUBLE_EQ(
                    result.cross_ultimas[i][j][k],
                    result.cross_ultimas[k][j][i]);
            }
        }
    }
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     DiagonalMatchesKeyRateUltima)
{
    const auto yield_curve = make_yield_curve();
    const auto volatility_curve = make_volatility_curve();
    const auto quote = make_quote();

    const auto cross_result =
        swaption_volatility_curve_cross_ultima(
            yield_curve, volatility_curve, quote);

    const auto key_rate_result =
        swaption_volatility_curve_ultima(
            yield_curve, volatility_curve, quote);

    for (std::size_t i = 0; i < volatility_curve.volatilities.size(); ++i) {
        EXPECT_NEAR(
            cross_result.cross_ultimas[i][i][i],
            key_rate_result.key_rate_ultimas[i],
            1.0e-8);
    }
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     RepeatedIndexMatchesDirectSixPointStencil)
{
    const auto yield_curve = make_yield_curve();
    const auto curve = make_volatility_curve();
    const auto quote = make_quote();

    SwaptionVolatilityCurveCrossUltimaOptions options;
    options.volatility_bump_size = 1.0e-3;

    const auto result = swaption_volatility_curve_cross_ultima(
        yield_curve, curve, quote, options);

    constexpr std::size_t repeated = 1;
    constexpr std::size_t distinct = 2;
    const double h = options.volatility_bump_size;

    auto pp = curve;
    auto zp = curve;
    auto mp = curve;
    auto pm = curve;
    auto zm = curve;
    auto mm = curve;

    pp.volatilities[repeated] += h;
    pp.volatilities[distinct] += h;

    zp.volatilities[distinct] += h;

    mp.volatilities[repeated] -= h;
    mp.volatilities[distinct] += h;

    pm.volatilities[repeated] += h;
    pm.volatilities[distinct] -= h;

    zm.volatilities[distinct] -= h;

    mm.volatilities[repeated] -= h;
    mm.volatilities[distinct] -= h;

    const double numerator =
        price_with_vols(yield_curve, pp, quote) -
        2.0 * price_with_vols(yield_curve, zp, quote) +
        price_with_vols(yield_curve, mp, quote) -
        price_with_vols(yield_curve, pm, quote) +
        2.0 * price_with_vols(yield_curve, zm, quote) -
        price_with_vols(yield_curve, mm, quote);

    const double expected =
        numerator / (2.0 * result.price * h * h * h);

    EXPECT_NEAR(
        result.cross_ultimas[repeated][repeated][distinct],
        expected,
        1.0e-8);
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     ThreeDistinctIndicesGiveZeroOutsideInterpolationSupport)
{
    const auto result = swaption_volatility_curve_cross_ultima(
        make_yield_curve(), make_volatility_curve(), make_quote());

    // At expiry 1.5, only the 1y and 2y volatility nodes
    // influence the linearly interpolated expiry volatility.
    EXPECT_NEAR(result.cross_ultimas[0][1][2], 0.0, 1.0e-8);
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     ParallelUltimaEqualsSumOfTensorEntries)
{
    const auto result = swaption_volatility_curve_cross_ultima(
        make_yield_curve(), make_volatility_curve(), make_quote());

    long double sum = 0.0L;

    for (const auto& first_slice : result.cross_ultimas) {
        for (const auto& second_slice : first_slice) {
            for (double value : second_slice) {
                sum += static_cast<long double>(value);
            }
        }
    }

    EXPECT_NEAR(
        result.parallel_ultima,
        static_cast<double>(sum),
        1.0e-10);
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     ParallelUltimaMatchesDirectParallelBump)
{
    const auto yield_curve = make_yield_curve();
    const auto curve = make_volatility_curve();
    const auto quote = make_quote();

    SwaptionVolatilityCurveCrossUltimaOptions options;
    options.volatility_bump_size = 1.0e-3;

    const auto result = swaption_volatility_curve_cross_ultima(
        yield_curve, curve, quote, options);

    const double expected = direct_parallel_ultima(
        yield_curve, curve, quote,
        options.volatility_bump_size, result.price);

    EXPECT_NEAR(result.parallel_ultima, expected, 3.0e-3);
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     PreservesOriginalNodeOrder)
{
    const auto yield_curve = make_yield_curve();
    const auto original = make_volatility_curve();
    const auto quote = make_quote();

    const auto original_result =
        swaption_volatility_curve_cross_ultima(
            yield_curve, original, quote);

    const std::vector<std::size_t> permutation = {3, 0, 4, 1, 2};

    SwaptionVolatilityCurve shuffled;

    for (std::size_t index : permutation) {
        shuffled.maturities.push_back(original.maturities[index]);
        shuffled.volatilities.push_back(original.volatilities[index]);
    }

    const auto shuffled_result =
        swaption_volatility_curve_cross_ultima(
            yield_curve, shuffled, quote);

    for (std::size_t i = 0; i < permutation.size(); ++i) {
        for (std::size_t j = 0; j < permutation.size(); ++j) {
            for (std::size_t k = 0; k < permutation.size(); ++k) {
                EXPECT_NEAR(
                    shuffled_result.cross_ultimas[i][j][k],
                    original_result.cross_ultimas
                        [permutation[i]][permutation[j]][permutation[k]],
                    1.0e-8);
            }
        }
    }

    EXPECT_NEAR(
        shuffled_result.parallel_ultima,
        original_result.parallel_ultima,
        1.0e-8);
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     SupportsNormalVolatility)
{
    const auto result = swaption_volatility_curve_cross_ultima(
        make_yield_curve(), make_volatility_curve(),
        make_quote(SwaptionVolatilityType::Normal));

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.parallel_ultima));
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     SupportsReceiverSwaptions)
{
    const auto result = swaption_volatility_curve_cross_ultima(
        make_yield_curve(), make_volatility_curve(),
        make_quote(SwaptionVolatilityType::Lognormal,
                   SwaptionType::Receiver));

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.parallel_ultima));
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     SupportsCustomBump)
{
    SwaptionVolatilityCurveCrossUltimaOptions options;
    options.volatility_bump_size = 5.0e-4;

    const auto result = swaption_volatility_curve_cross_ultima(
        make_yield_curve(), make_volatility_curve(),
        make_quote(), options);

    EXPECT_TRUE(std::isfinite(result.parallel_ultima));
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     RejectsZeroBump)
{
    SwaptionVolatilityCurveCrossUltimaOptions options;
    options.volatility_bump_size = 0.0;

    EXPECT_THROW(
        swaption_volatility_curve_cross_ultima(
            make_yield_curve(), make_volatility_curve(),
            make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     RejectsNonFiniteBump)
{
    SwaptionVolatilityCurveCrossUltimaOptions options;
    options.volatility_bump_size =
        std::numeric_limits<double>::infinity();

    EXPECT_THROW(
        swaption_volatility_curve_cross_ultima(
            make_yield_curve(), make_volatility_curve(),
            make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     RejectsBumpNotSmallerThanHalfMinimumVolatility)
{
    SwaptionVolatilityCurveCrossUltimaOptions options;
    options.volatility_bump_size = 0.09;

    EXPECT_THROW(
        swaption_volatility_curve_cross_ultima(
            make_yield_curve(), make_volatility_curve(),
            make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     RejectsMismatchedCurveSizes)
{
    auto curve = make_volatility_curve();
    curve.volatilities.pop_back();

    EXPECT_THROW(
        swaption_volatility_curve_cross_ultima(
            make_yield_curve(), curve, make_quote()),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     RejectsDuplicateMaturities)
{
    auto curve = make_volatility_curve();
    curve.maturities[2] = curve.maturities[1];

    EXPECT_THROW(
        swaption_volatility_curve_cross_ultima(
            make_yield_curve(), curve, make_quote()),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     RejectsNonPositiveVolatility)
{
    auto curve = make_volatility_curve();
    curve.volatilities[0] = 0.0;

    EXPECT_THROW(
        swaption_volatility_curve_cross_ultima(
            make_yield_curve(), curve, make_quote()),
        std::invalid_argument);
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     TensorObeysScalarVolatilityChainRule)
{
    const auto yield_curve = make_yield_curve();
    const auto curve = make_volatility_curve();
    const auto quote = make_quote();

    constexpr double h = 1.0e-3;

    SwaptionVolatilityCurveCrossUltimaOptions options;
    options.volatility_bump_size = h;

    const auto result = swaption_volatility_curve_cross_ultima(
        yield_curve, curve, quote, options);

    auto scalar_quote = quote;
    scalar_quote.volatility =
        0.5 * (curve.volatilities[1] + curve.volatilities[2]);

    const double base =
        price_swaption_from_curve(yield_curve, scalar_quote);

    auto price_at = [&](double shift) {
        auto shifted = scalar_quote;
        shifted.volatility += shift;
        return price_swaption_from_curve(yield_curve, shifted);
    };

    const long double numerator =
        static_cast<long double>(price_at(h)) -
        2.0L * static_cast<long double>(price_at(0.5 * h)) +
        2.0L * static_cast<long double>(price_at(-0.5 * h)) -
        static_cast<long double>(price_at(-h));

    const double effective_h = 0.5 * h;

    const double scalar_ultima = static_cast<double>(
        numerator /
        (2.0L * base * effective_h * effective_h * effective_h));

    // Both interpolation weights are 0.5, so every active
    // third-order tensor component is 0.5^3 times the scalar result.
    constexpr double expected_weight = 0.125;

    EXPECT_NEAR(
        result.cross_ultimas[1][1][1],
        expected_weight * scalar_ultima,
        5.0e-3);

    EXPECT_NEAR(
        result.cross_ultimas[1][1][2],
        expected_weight * scalar_ultima,
        5.0e-3);

    EXPECT_NEAR(
        result.cross_ultimas[1][2][2],
        expected_weight * scalar_ultima,
        5.0e-3);

    EXPECT_NEAR(
        result.cross_ultimas[2][2][2],
        expected_weight * scalar_ultima,
        5.0e-3);

    EXPECT_NEAR(
        result.parallel_ultima,
        scalar_ultima,
        5.0e-3);
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     InactiveNodesHaveZeroThirdOrderSensitivities)
{
    const auto result = swaption_volatility_curve_cross_ultima(
        make_yield_curve(), make_volatility_curve(), make_quote());

    for (std::size_t i = 0; i < 5; ++i) {
        for (std::size_t j = 0; j < 5; ++j) {
            for (std::size_t k = 0; k < 5; ++k) {
                const bool all_active =
                    (i == 1 || i == 2) &&
                    (j == 1 || j == 2) &&
                    (k == 1 || k == 2);

                if (!all_active) {
                    EXPECT_NEAR(
                        result.cross_ultimas[i][j][k],
                        0.0,
                        1.0e-8);
                }
            }
        }
    }
}

TEST(SwaptionVolatilityCurveCrossUltimaTest,
     ProducesFiniteEstimatesAcrossBumpSizes)
{
    const auto yield_curve = make_yield_curve();
    const auto curve = make_volatility_curve();
    const auto quote = make_quote();

    const std::vector<double> bumps{
        2.0e-3, 1.0e-3, 5.0e-4, 2.5e-4, 1.25e-4
    };

    double previous = 0.0;
    bool has_previous = false;

    for (double h : bumps) {
        SwaptionVolatilityCurveCrossUltimaOptions options;
        options.volatility_bump_size = h;

        const auto result = swaption_volatility_curve_cross_ultima(
            yield_curve, curve, quote, options);

        EXPECT_TRUE(std::isfinite(result.parallel_ultima));

        if (has_previous) {
            const double change =
                std::abs(result.parallel_ultima - previous);

            EXPECT_TRUE(std::isfinite(change));
        }

        previous = result.parallel_ultima;
        has_previous = true;
    }
}

} // namespace quant
