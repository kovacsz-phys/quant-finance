#include "quant/swaption_curve_duration.hpp"

#include <gtest/gtest.h>
#include <algorithm>

#include <cmath>
#include <numeric>
#include <stdexcept>

namespace {

quant::ZeroCouponYieldCurve make_curve()
{
    // Deliberately unsorted to check that results retain input-node order.
    return {{3.0, 1.0, 5.0, 2.0},
            {0.034, 0.030, 0.035, 0.032}};
}

quant::SwaptionCurveRiskQuote make_quote(
    quant::SwaptionType type = quant::SwaptionType::Payer)
{
    return {1.0,
            {2.0, 3.0, 4.0, 5.0},
            0.040,
            1'000'000.0,
            type,
            0.20,
            quant::SwaptionVolatilityType::Lognormal};
}

} // namespace

TEST(SwaptionCurveDurationTest, CalculatesFinitePayerAndReceiverDurations)
{
    const auto curve = make_curve();

    for (const auto type : {quant::SwaptionType::Payer,
                            quant::SwaptionType::Receiver}) {
        const auto result =
            quant::swaption_curve_duration(curve, make_quote(type));

        EXPECT_TRUE(std::isfinite(result.price));
        EXPECT_GT(result.price, 0.0);
        EXPECT_TRUE(std::isfinite(result.parallel_effective_duration));
        ASSERT_EQ(result.key_rate_effective_durations.size(),
                  curve.maturities.size());

        for (const double duration : result.key_rate_effective_durations) {
            EXPECT_TRUE(std::isfinite(duration));
        }
    }
}

TEST(SwaptionCurveDurationTest, KeyRateDurationsAggregateToParallelDuration)
{
    const auto result =
        quant::swaption_curve_duration(make_curve(), make_quote());

    const double aggregate = std::accumulate(
        result.key_rate_effective_durations.begin(),
        result.key_rate_effective_durations.end(),
        0.0);

    EXPECT_NEAR(aggregate,
                result.parallel_effective_duration,
                1.0e-5 * std::max(
                    1.0, std::abs(result.parallel_effective_duration)));
}

TEST(SwaptionCurveDurationTest, UsesConfiguredBumpInNormalization)
{
    const auto curve = make_curve();
    const auto quote = make_quote();

    quant::SwaptionCurveRiskOptions options;
    options.bump_size = 5.0e-5;

    const auto risk = quant::swaption_curve_risk(curve, quote, options);
    const auto duration =
        quant::swaption_curve_duration(curve, quote, options);

    const double denominator = risk.price * options.bump_size;

    EXPECT_NEAR(duration.price, risk.price, 1.0e-12);
    EXPECT_NEAR(duration.parallel_effective_duration,
                -risk.parallel_dv01 / denominator,
                1.0e-12);

    ASSERT_EQ(duration.key_rate_effective_durations.size(),
              risk.key_rate_dv01.size());

    for (std::size_t i = 0; i < risk.key_rate_dv01.size(); ++i) {
        EXPECT_NEAR(duration.key_rate_effective_durations[i],
                    -risk.key_rate_dv01[i] / denominator,
                    1.0e-12);
    }
}

TEST(SwaptionCurveDurationTest, PreservesOriginalCurveNodeOrder)
{
    const auto curve = make_curve();
    const auto quote = make_quote();

    const auto risk = quant::swaption_curve_risk(curve, quote);
    const auto duration = quant::swaption_curve_duration(curve, quote);

    ASSERT_EQ(duration.key_rate_effective_durations.size(),
              curve.maturities.size());

    const double denominator = risk.price * 1.0e-4;

    for (std::size_t i = 0; i < curve.maturities.size(); ++i) {
        EXPECT_NEAR(duration.key_rate_effective_durations[i],
                    -risk.key_rate_dv01[i] / denominator,
                    1.0e-12);
    }
}

TEST(SwaptionCurveDurationTest, RejectsZeroPriceSwaption)
{
    auto quote = make_quote();
    quote.fixed_rate = 1.0;
    quote.volatility = 0.0;

    EXPECT_THROW(
        quant::swaption_curve_duration(make_curve(), quote),
        std::domain_error);
}

TEST(SwaptionCurveDurationTest, RejectsInvalidBumpSize)
{
    quant::SwaptionCurveRiskOptions options;
    options.bump_size = 0.0;

    EXPECT_THROW(
        quant::swaption_curve_duration(make_curve(), make_quote(), options),
        std::invalid_argument);
}
