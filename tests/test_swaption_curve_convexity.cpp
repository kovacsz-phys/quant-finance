#include "quant/swaption_curve_convexity.hpp"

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

TEST(SwaptionCurveConvexityTest, CalculatesFinitePayerAndReceiverConvexities)
{
    const auto curve = make_curve();

    for (const auto type : {quant::SwaptionType::Payer,
                            quant::SwaptionType::Receiver}) {
        const auto result =
            quant::swaption_curve_convexity(curve, make_quote(type));

        EXPECT_TRUE(std::isfinite(result.price));
        EXPECT_GT(result.price, 0.0);
        EXPECT_TRUE(
            std::isfinite(result.parallel_effective_convexity));

        ASSERT_EQ(result.key_rate_effective_convexities.size(),
                  curve.maturities.size());

        for (const double convexity :
             result.key_rate_effective_convexities) {
            EXPECT_TRUE(std::isfinite(convexity));
        }
    }
}

TEST(SwaptionCurveConvexityTest, SupportsBlackAndBachelierVolatility)
{
    const auto curve = make_curve();

    for (const auto volatility_type :
         {quant::SwaptionVolatilityType::Lognormal,
          quant::SwaptionVolatilityType::Normal}) {
        const auto result = quant::swaption_curve_convexity(
            curve, make_quote(quant::SwaptionType::Payer,
                              volatility_type));

        EXPECT_GT(result.price, 0.0);
        EXPECT_TRUE(
            std::isfinite(result.parallel_effective_convexity));
    }
}

TEST(SwaptionCurveConvexityTest, MatchesDirectParallelSecondDifference)
{
    const auto curve = make_curve();
    const auto quote = make_quote();

    quant::SwaptionCurveRiskOptions options;
    options.bump_size = 1.0e-4;

    const auto result =
        quant::swaption_curve_convexity(curve, quote, options);

    auto up = curve;
    auto down = curve;

    for (double& rate : up.continuously_compounded_yields) {
        rate += options.bump_size;
    }

    for (double& rate : down.continuously_compounded_yields) {
        rate -= options.bump_size;
    }

    const double expected =
        (quant::price_swaption_from_curve(up, quote)
         - 2.0 * result.price
         + quant::price_swaption_from_curve(down, quote)) /
        (result.price * options.bump_size * options.bump_size);

    EXPECT_NEAR(result.parallel_effective_convexity,
                expected, 1.0e-10);
}

TEST(SwaptionCurveConvexityTest, PreservesOriginalCurveNodeOrder)
{
    const auto curve = make_curve();
    const auto quote = make_quote();

    const auto result =
        quant::swaption_curve_convexity(curve, quote);

    ASSERT_EQ(result.key_rate_effective_convexities.size(),
              curve.maturities.size());

    // Reconstruct each key-rate bump independently in original
    // curve-node order and compare its second finite difference.
    const std::vector<double> sorted_maturities =
        {1.0, 2.0, 3.0, 5.0};

    const double h = 1.0e-4;
    const double denominator = result.price * h * h;

    for (std::size_t i = 0; i < curve.maturities.size(); ++i) {
        auto up = curve;
        auto down = curve;

        const std::size_t sorted_index =
            static_cast<std::size_t>(
                std::lower_bound(sorted_maturities.begin(),
                                 sorted_maturities.end(),
                                 curve.maturities[i]) -
                sorted_maturities.begin());

        for (std::size_t j = 0; j < curve.maturities.size(); ++j) {
            double weight = 0.0;

            if (curve.maturities[j] <= sorted_maturities.front()) {
                weight = sorted_index == 0 ? 1.0 : 0.0;
            } else if (curve.maturities[j] >= sorted_maturities.back()) {
                weight = sorted_index + 1 == sorted_maturities.size()
                    ? 1.0 : 0.0;
            } else {
                const auto upper = std::upper_bound(
                    sorted_maturities.begin(), sorted_maturities.end(),
                    curve.maturities[j]);
                const std::size_t r =
                    static_cast<std::size_t>(
                        upper - sorted_maturities.begin());
                const std::size_t l = r - 1;
                const double w =
                    (curve.maturities[j] - sorted_maturities[l]) /
                    (sorted_maturities[r] - sorted_maturities[l]);

                if (sorted_index == l) weight = 1.0 - w;
                if (sorted_index == r) weight = w;
            }

            up.continuously_compounded_yields[j] += h * weight;
            down.continuously_compounded_yields[j] -= h * weight;
        }

        const double expected =
            (quant::price_swaption_from_curve(up, quote)
             - 2.0 * result.price
             + quant::price_swaption_from_curve(down, quote)) /
            denominator;

        EXPECT_NEAR(result.key_rate_effective_convexities[i],
                    expected, 1.0e-10);
    }
}

TEST(SwaptionCurveConvexityTest, UsesConfiguredBumpSize)
{
    const auto curve = make_curve();
    const auto quote = make_quote();

    quant::SwaptionCurveRiskOptions options;
    options.bump_size = 5.0e-5;

    const auto result =
        quant::swaption_curve_convexity(curve, quote, options);

    auto up = curve;
    auto down = curve;

    for (double& rate : up.continuously_compounded_yields) {
        rate += options.bump_size;
    }

    for (double& rate : down.continuously_compounded_yields) {
        rate -= options.bump_size;
    }

    const double expected =
        (quant::price_swaption_from_curve(up, quote)
         - 2.0 * result.price
         + quant::price_swaption_from_curve(down, quote)) /
        (result.price * options.bump_size * options.bump_size);

    EXPECT_NEAR(result.parallel_effective_convexity,
                expected, 1.0e-10);
}

TEST(SwaptionCurveConvexityTest, RejectsZeroPriceSwaption)
{
    auto quote = make_quote();
    quote.fixed_rate = 1.0;
    quote.volatility = 0.0;

    EXPECT_THROW(
        quant::swaption_curve_convexity(make_curve(), quote),
        std::domain_error);
}

TEST(SwaptionCurveConvexityTest, RejectsInvalidBumpSize)
{
    quant::SwaptionCurveRiskOptions options;
    options.bump_size = 0.0;

    EXPECT_THROW(
        quant::swaption_curve_convexity(
            make_curve(), make_quote(), options),
        std::invalid_argument);
}
