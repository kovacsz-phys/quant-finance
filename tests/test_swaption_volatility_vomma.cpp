#include "quant/swaption_volatility_vomma.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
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

TEST(SwaptionVolatilityVommaTest, CalculatesFiniteNormalizedVomma)
{
    const auto result =
        quant::swaption_volatility_vomma(make_curve(), make_quote());

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.normalized_vomma));
}

TEST(SwaptionVolatilityVommaTest, MatchesDirectCentralFiniteDifference)
{
    const auto curve = make_curve();
    const auto quote = make_quote();

    quant::SwaptionVolatilityVommaOptions options;
    options.volatility_bump_size = 1.0e-4;

    const auto result =
        quant::swaption_volatility_vomma(curve, quote, options);

    auto vol_up = quote;
    auto vol_down = quote;
    vol_up.volatility += options.volatility_bump_size;
    vol_down.volatility -= options.volatility_bump_size;

    const double expected =
        (quant::price_swaption_from_curve(curve, vol_up)
         - 2.0 * result.price
         + quant::price_swaption_from_curve(curve, vol_down)) /
        (result.price *
         options.volatility_bump_size *
         options.volatility_bump_size);

    EXPECT_NEAR(result.normalized_vomma, expected, 1.0e-8);
}

TEST(SwaptionVolatilityVommaTest, SupportsBlackAndBachelierVolatility)
{
    for (const auto volatility_type :
         {quant::SwaptionVolatilityType::Lognormal,
          quant::SwaptionVolatilityType::Normal}) {
        const auto result = quant::swaption_volatility_vomma(
            make_curve(),
            make_quote(quant::SwaptionType::Payer, volatility_type));

        EXPECT_GT(result.price, 0.0);
        EXPECT_TRUE(std::isfinite(result.normalized_vomma));
    }
}

TEST(SwaptionVolatilityVommaTest, SupportsReceiverSwaptions)
{
    const auto result = quant::swaption_volatility_vomma(
        make_curve(), make_quote(quant::SwaptionType::Receiver));

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.normalized_vomma));
}

TEST(SwaptionVolatilityVommaTest, RejectsZeroVolatilityBump)
{
    quant::SwaptionVolatilityVommaOptions options;
    options.volatility_bump_size = 0.0;

    EXPECT_THROW(
        quant::swaption_volatility_vomma(
            make_curve(), make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionVolatilityVommaTest, RejectsNonFiniteVolatilityBump)
{
    quant::SwaptionVolatilityVommaOptions options;
    options.volatility_bump_size =
        std::numeric_limits<double>::infinity();

    EXPECT_THROW(
        quant::swaption_volatility_vomma(
            make_curve(), make_quote(), options),
        std::invalid_argument);
}

TEST(SwaptionVolatilityVommaTest, RejectsVolatilityBumpAtOrAboveQuote)
{
    auto quote = make_quote();
    quote.volatility = 1.0e-4;

    quant::SwaptionVolatilityVommaOptions options;
    options.volatility_bump_size = 1.0e-4;

    EXPECT_THROW(
        quant::swaption_volatility_vomma(
            make_curve(), quote, options),
        std::invalid_argument);
}

TEST(SwaptionVolatilityVommaTest, RejectsZeroVolatilityQuote)
{
    auto quote = make_quote();
    quote.volatility = 0.0;

    EXPECT_THROW(
        quant::swaption_volatility_vomma(make_curve(), quote),
        std::invalid_argument);
}

TEST(SwaptionVolatilityVommaTest, RejectsNonFiniteVolatilityQuote)
{
    auto quote = make_quote();
    quote.volatility = std::numeric_limits<double>::quiet_NaN();

    EXPECT_THROW(
        quant::swaption_volatility_vomma(make_curve(), quote),
        std::invalid_argument);
}

TEST(SwaptionVolatilityVommaTest, SupportsCustomVolatilityBump)
{
    quant::SwaptionVolatilityVommaOptions options;
    options.volatility_bump_size = 5.0e-4;

    const auto result =
        quant::swaption_volatility_vomma(
            make_curve(), make_quote(), options);

    EXPECT_GT(result.price, 0.0);
    EXPECT_TRUE(std::isfinite(result.normalized_vomma));
}
