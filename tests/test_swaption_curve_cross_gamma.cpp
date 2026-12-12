#include "quant/swaption_curve_cross_gamma.hpp"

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

TEST(SwaptionCurveCrossGammaTest, CalculatesFiniteSymmetricMatrix)
{
    const auto curve = make_curve();
    const auto result =
        quant::swaption_curve_cross_gamma(curve, make_quote());

    const std::size_t n = curve.maturities.size();

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.parallel_effective_convexity));

    ASSERT_EQ(result.key_rate_cross_gammas.size(), n);

    for (std::size_t i = 0; i < n; ++i) {
        ASSERT_EQ(result.key_rate_cross_gammas[i].size(), n);

        for (std::size_t j = 0; j < n; ++j) {
            EXPECT_TRUE(
                std::isfinite(result.key_rate_cross_gammas[i][j]));

            EXPECT_DOUBLE_EQ(
                result.key_rate_cross_gammas[i][j],
                result.key_rate_cross_gammas[j][i]);
        }
    }
}

TEST(SwaptionCurveCrossGammaTest, MatchesDirectMixedFiniteDifference)
{
    const auto curve = make_curve();
    const auto quote = make_quote();

    quant::SwaptionCurveRiskOptions options;
    options.bump_size = 1.0e-4;

    const auto result =
        quant::swaption_curve_cross_gamma(curve, quote, options);

    // Curve nodes 1Y and 3Y are at original indices 1 and 0.
    auto pp = curve;
    auto pm = curve;
    auto mp = curve;
    auto mm = curve;

    const double h = options.bump_size;

    for (std::size_t i = 0; i < curve.maturities.size(); ++i) {
        const double bump_1y =
            curve.maturities[i] == 1.0 ? h : 0.0;
        const double bump_3y =
            curve.maturities[i] == 3.0 ? h : 0.0;

        pp.continuously_compounded_yields[i] +=
            bump_1y + bump_3y;
        pm.continuously_compounded_yields[i] +=
            bump_1y - bump_3y;
        mp.continuously_compounded_yields[i] +=
            -bump_1y + bump_3y;
        mm.continuously_compounded_yields[i] +=
            -bump_1y - bump_3y;
    }

    const double expected =
        (quant::price_swaption_from_curve(pp, quote)
         - quant::price_swaption_from_curve(pm, quote)
         - quant::price_swaption_from_curve(mp, quote)
         + quant::price_swaption_from_curve(mm, quote)) /
        (4.0 * result.price * h * h);

    EXPECT_NEAR(result.key_rate_cross_gammas[1][0],
                expected, 1.0e-8);
}

TEST(SwaptionCurveCrossGammaTest, MatrixReproducesParallelConvexity)
{
    const auto result =
        quant::swaption_curve_cross_gamma(make_curve(), make_quote());

    double matrix_sum = 0.0;

    for (const auto& row : result.key_rate_cross_gammas) {
        for (const double value : row) {
            matrix_sum += value;
        }
    }

    const double tolerance =
        1.0e-5 *
        std::max(1.0,
                 std::abs(result.parallel_effective_convexity));

    EXPECT_NEAR(matrix_sum,
                result.parallel_effective_convexity,
                tolerance);
}

TEST(SwaptionCurveCrossGammaTest, SupportsBlackAndBachelierVolatility)
{
    const auto curve = make_curve();

    for (const auto volatility_type :
         {quant::SwaptionVolatilityType::Lognormal,
          quant::SwaptionVolatilityType::Normal}) {
        const auto result = quant::swaption_curve_cross_gamma(
            curve, make_quote(quant::SwaptionType::Payer,
                              volatility_type));

        EXPECT_GT(result.price, 0.0);
        EXPECT_TRUE(
            std::isfinite(result.parallel_effective_convexity));
        EXPECT_EQ(result.key_rate_cross_gammas.size(),
                  curve.maturities.size());
    }
}

TEST(SwaptionCurveCrossGammaTest, SupportsReceiverSwaptions)
{
    const auto result = quant::swaption_curve_cross_gamma(
        make_curve(), make_quote(quant::SwaptionType::Receiver));

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(
        std::isfinite(result.parallel_effective_convexity));
}

TEST(SwaptionCurveCrossGammaTest, PreservesOriginalCurveNodeOrder)
{
    const auto curve = make_curve();
    const auto quote = make_quote();

    const auto result =
        quant::swaption_curve_cross_gamma(curve, quote);

    // The original order is 3Y, 1Y, 5Y, 2Y.
    // The matrix must therefore have its 1Y node at index 1.
    auto up = curve;
    auto down = curve;

    constexpr double h = 1.0e-4;

    for (std::size_t i = 0; i < curve.maturities.size(); ++i) {
        if (curve.maturities[i] == 1.0) {
            up.continuously_compounded_yields[i] += h;
            down.continuously_compounded_yields[i] -= h;
        }
    }

    const double expected =
        (quant::price_swaption_from_curve(up, quote)
         - 2.0 * result.price
         + quant::price_swaption_from_curve(down, quote)) /
        (result.price * h * h);

    EXPECT_NEAR(result.key_rate_cross_gammas[1][1],
                expected, 1.0e-8);
}

TEST(SwaptionCurveCrossGammaTest, UsesConfiguredBumpSize)
{
    const auto curve = make_curve();
    const auto quote = make_quote();

    quant::SwaptionCurveRiskOptions options;
    options.bump_size = 5.0e-5;

    const auto result =
        quant::swaption_curve_cross_gamma(curve, quote, options);

    EXPECT_TRUE(
        std::isfinite(result.key_rate_cross_gammas[0][1]));
    EXPECT_TRUE(
        std::isfinite(result.parallel_effective_convexity));
}

TEST(SwaptionCurveCrossGammaTest, RejectsInvalidBumpSize)
{
    quant::SwaptionCurveRiskOptions options;
    options.bump_size = 0.0;

    EXPECT_THROW(
        quant::swaption_curve_cross_gamma(
            make_curve(), make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionCurveCrossGammaTest, RejectsZeroPriceSwaption)
{
    auto quote = make_quote();
    quote.fixed_rate = 1.0;
    quote.volatility = 0.0;

    EXPECT_THROW(
        quant::swaption_curve_cross_gamma(make_curve(), quote),
        std::domain_error);
}
