#include "quant/interest_rate_derivative_risk.hpp"
#include "quant/coupon_bond_options.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {

quant::SwaptionMarketQuote make_quote(quant::SwaptionType type)
{
    return {
        1.0,
        {1.5, 2.0, 2.5, 3.0},
        0.045,
        1'000'000.0,
        type,
        std::numeric_limits<double>::quiet_NaN()
    };
}

std::vector<double> make_cash_flows(
    const quant::SwaptionMarketQuote& quote)
{
    std::vector<double> cash_flows;
    double previous_time = quote.expiry;

    for (std::size_t i = 0; i < quote.payment_times.size(); ++i) {
        const double accrual = quote.payment_times[i] - previous_time;
        double amount = quote.notional * quote.fixed_rate * accrual;

        if (i + 1 == quote.payment_times.size()) {
            amount += quote.notional;
        }

        cash_flows.push_back(amount);
        previous_time = quote.payment_times[i];
    }

    return cash_flows;
}

double vasicek_price(
    double initial_rate,
    const quant::SwaptionMarketQuote& quote,
    const quant::VasicekParameters& parameters)
{
    const auto cash_flows = make_cash_flows(quote);

    if (quote.type == quant::SwaptionType::Payer) {
        return quant::vasicek_coupon_bond_put_price(
            initial_rate, quote.expiry, quote.payment_times,
            cash_flows, quote.notional, parameters);
    }

    return quant::vasicek_coupon_bond_call_price(
        initial_rate, quote.expiry, quote.payment_times,
        cash_flows, quote.notional, parameters);
}

double cir_price(
    double initial_rate,
    const quant::SwaptionMarketQuote& quote,
    const quant::CIRParameters& parameters)
{
    const auto cash_flows = make_cash_flows(quote);

    if (quote.type == quant::SwaptionType::Payer) {
        return quant::cir_coupon_bond_put_price(
            initial_rate, quote.expiry, quote.payment_times,
            cash_flows, quote.notional, parameters);
    }

    return quant::cir_coupon_bond_call_price(
        initial_rate, quote.expiry, quote.payment_times,
        cash_flows, quote.notional, parameters);
}

} // namespace

TEST(InterestRateDerivativeRiskTest,
     CalculatesVasicekPayerSensitivities)
{
    const double initial_rate = 0.04;
    const auto quote = make_quote(quant::SwaptionType::Payer);
    const quant::VasicekParameters parameters{0.6, 0.05, 0.015};

    const auto result = quant::vasicek_swaption_model_sensitivities(
        initial_rate, quote, parameters);

    const double h = 1.0e-5;

    auto up = parameters;
    auto down = parameters;
    up.mean_reversion_rate += h;
    down.mean_reversion_rate -= h;

    EXPECT_NEAR(result.price, vasicek_price(initial_rate, quote, parameters),
                1.0e-8);
    EXPECT_NEAR(result.mean_reversion_sensitivity,
                (vasicek_price(initial_rate, quote, up) -
                 vasicek_price(initial_rate, quote, down)) / (2.0 * h),
                1.0e-8);

    up = parameters;
    down = parameters;
    up.long_run_rate += h;
    down.long_run_rate -= h;

    EXPECT_NEAR(result.long_run_rate_sensitivity,
                (vasicek_price(initial_rate, quote, up) -
                 vasicek_price(initial_rate, quote, down)) / (2.0 * h),
                1.0e-8);

    up = parameters;
    down = parameters;
    up.volatility += h;
    down.volatility -= h;

    EXPECT_NEAR(result.volatility_sensitivity,
                (vasicek_price(initial_rate, quote, up) -
                 vasicek_price(initial_rate, quote, down)) / (2.0 * h),
                1.0e-8);
}

TEST(InterestRateDerivativeRiskTest,
     CalculatesCIRReceiverSensitivities)
{
    const double initial_rate = 0.04;
    const auto quote = make_quote(quant::SwaptionType::Receiver);
    const quant::CIRParameters parameters{0.7, 0.05, 0.12};

    const auto result = quant::cir_swaption_model_sensitivities(
        initial_rate, quote, parameters);

    const double h = 1.0e-5;

    auto up = parameters;
    auto down = parameters;
    up.mean_reversion_rate += h;
    down.mean_reversion_rate -= h;

    EXPECT_NEAR(result.price, cir_price(initial_rate, quote, parameters),
                1.0e-8);
    EXPECT_NEAR(result.mean_reversion_sensitivity,
                (cir_price(initial_rate, quote, up) -
                 cir_price(initial_rate, quote, down)) / (2.0 * h),
                1.0e-8);

    up = parameters;
    down = parameters;
    up.long_run_rate += h;
    down.long_run_rate -= h;

    EXPECT_NEAR(result.long_run_rate_sensitivity,
                (cir_price(initial_rate, quote, up) -
                 cir_price(initial_rate, quote, down)) / (2.0 * h),
                1.0e-8);

    up = parameters;
    down = parameters;
    up.volatility += h;
    down.volatility -= h;

    EXPECT_NEAR(result.volatility_sensitivity,
                (cir_price(initial_rate, quote, up) -
                 cir_price(initial_rate, quote, down)) / (2.0 * h),
                1.0e-8);
}

TEST(InterestRateDerivativeRiskTest,
     HandlesZeroVolatilityWithForwardDifference)
{
    const double initial_rate = 0.04;
    const auto quote = make_quote(quant::SwaptionType::Payer);
    const quant::VasicekParameters parameters{0.6, 0.05, 0.0};

    const auto result = quant::vasicek_swaption_model_sensitivities(
        initial_rate, quote, parameters);

    const double h = 1.0e-5;
    auto bumped = parameters;
    bumped.volatility += h;

    const double expected =
        (vasicek_price(initial_rate, quote, bumped) -
         vasicek_price(initial_rate, quote, parameters)) / h;

    EXPECT_TRUE(std::isfinite(result.volatility_sensitivity));
    EXPECT_NEAR(result.volatility_sensitivity, expected, 1.0e-8);
}

TEST(InterestRateDerivativeRiskTest, RejectsInvalidSensitivitySteps)
{
    auto options = quant::SwaptionSensitivityOptions{};
    options.volatility_step = 0.0;

    EXPECT_THROW(
        quant::vasicek_swaption_model_sensitivities(
            0.04, make_quote(quant::SwaptionType::Payer),
            {0.6, 0.05, 0.015}, options),
        std::invalid_argument);
}

TEST(InterestRateDerivativeRiskTest, RejectsInvalidModelParameters)
{
    const auto quote = make_quote(quant::SwaptionType::Payer);

    EXPECT_THROW(
        quant::vasicek_swaption_model_sensitivities(
            0.04, quote, {0.0, 0.05, 0.015}),
        std::invalid_argument);

    EXPECT_THROW(
        quant::cir_swaption_model_sensitivities(
            0.04, quote, {0.7, 0.0, 0.12}),
        std::invalid_argument);

    EXPECT_THROW(
        quant::cir_swaption_model_sensitivities(
            -0.01, quote, {0.7, 0.05, 0.12}),
        std::invalid_argument);
}

TEST(InterestRateDerivativeRiskTest, RejectsInvalidPaymentSchedule)
{
    auto quote = make_quote(quant::SwaptionType::Payer);
    quote.payment_times = {1.5, 1.4, 2.0};

    EXPECT_THROW(
        quant::vasicek_swaption_model_sensitivities(
            0.04, quote, {0.6, 0.05, 0.015}),
        std::invalid_argument);
}
