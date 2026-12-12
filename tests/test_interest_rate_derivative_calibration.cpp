#include "quant/interest_rate_derivative_calibration.hpp"

#include "quant/coupon_bond_options.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {

using namespace quant;

constexpr double initial_rate = 0.04;
constexpr double notional = 1'000'000.0;

std::vector<SwaptionMarketQuote> make_vasicek_quotes(
    const VasicekParameters& parameters)
{
    const std::vector<double> expiries{
        0.5, 1.0, 1.5, 2.0, 0.5, 1.0, 1.5, 2.0
    };

    const std::vector<double> tenors{
        2.0, 2.0, 3.0, 3.0, 5.0, 5.0, 7.0, 7.0
    };

    const std::vector<double> fixed_rates{
        0.035, 0.040, 0.045, 0.050,
        0.055, 0.060, 0.045, 0.050
    };

    std::vector<SwaptionMarketQuote> quotes;

    for (std::size_t j = 0; j < expiries.size(); ++j)
    {
        const double expiry = expiries[j];
        const double maturity = expiry + tenors[j];

        std::vector<double> payment_times;

        for (double t = expiry + 1.0; t <= maturity + 1.0e-12; t += 1.0)
            payment_times.push_back(t);

        std::vector<double> cash_flows;
        double previous_time = expiry;

        for (std::size_t i = 0; i < payment_times.size(); ++i)
        {
            const double accrual = payment_times[i] - previous_time;

            double cash_flow =
                notional * fixed_rates[j] * accrual;

            if (i + 1 == payment_times.size())
                cash_flow += notional;

            cash_flows.push_back(cash_flow);
            previous_time = payment_times[i];
        }

        const SwaptionType type =
            j % 2 == 0 ? SwaptionType::Payer : SwaptionType::Receiver;

        const double market_price =
            type == SwaptionType::Payer
            ? vasicek_coupon_bond_put_price(
                initial_rate, expiry, payment_times,
                cash_flows, notional, parameters)
            : vasicek_coupon_bond_call_price(
                initial_rate, expiry, payment_times,
                cash_flows, notional, parameters);

        quotes.push_back({
            expiry,
            payment_times,
            fixed_rates[j],
            notional,
            type,
            market_price
        });
    }

    return quotes;
}

std::vector<SwaptionMarketQuote> make_cir_quotes(
    const CIRParameters& parameters)
{
    const std::vector<double> expiries{
        0.5, 1.0, 1.5, 2.0, 0.5, 1.0, 1.5, 2.0
    };

    const std::vector<double> tenors{
        2.0, 2.0, 3.0, 3.0, 5.0, 5.0, 7.0, 7.0
    };

    const std::vector<double> fixed_rates{
        0.035, 0.040, 0.045, 0.050,
        0.055, 0.060, 0.045, 0.050
    };

    std::vector<SwaptionMarketQuote> quotes;

    for (std::size_t j = 0; j < expiries.size(); ++j)
    {
        const double expiry = expiries[j];
        const double maturity = expiry + tenors[j];

        std::vector<double> payment_times;

        for (double t = expiry + 1.0; t <= maturity + 1.0e-12; t += 1.0)
            payment_times.push_back(t);

        std::vector<double> cash_flows;
        double previous_time = expiry;

        for (std::size_t i = 0; i < payment_times.size(); ++i)
        {
            const double accrual = payment_times[i] - previous_time;

            double cash_flow =
                notional * fixed_rates[j] * accrual;

            if (i + 1 == payment_times.size())
                cash_flow += notional;

            cash_flows.push_back(cash_flow);
            previous_time = payment_times[i];
        }

        const SwaptionType type =
            j % 2 == 0 ? SwaptionType::Payer : SwaptionType::Receiver;

        const double market_price =
            type == SwaptionType::Payer
            ? cir_coupon_bond_put_price(
                initial_rate, expiry, payment_times,
                cash_flows, notional, parameters)
            : cir_coupon_bond_call_price(
                initial_rate, expiry, payment_times,
                cash_flows, notional, parameters);

        quotes.push_back({
            expiry,
            payment_times,
            fixed_rates[j],
            notional,
            type,
            market_price
        });
    }

    return quotes;
}

const VasicekCalibrationBounds vasicek_bounds{
    0.1, 1.5,
    0.02, 0.15,
    0.005, 0.08
};

const CIRCalibrationBounds cir_bounds{
    0.3, 3.0,
    0.02, 0.10,
    0.03, 0.25
};

} // namespace

TEST(
    InterestRateDerivativeCalibrationTest,
    CalibratesVasicekToSyntheticSwaptionPrices)
{
    const VasicekParameters true_parameters{
        0.6, 0.08, 0.03
    };

    const auto market_quotes =
        make_vasicek_quotes(true_parameters);

    const VasicekParameters initial_guess{
        0.9, 0.06, 0.02
    };

    const auto result = calibrate_vasicek_swaptions(
        initial_rate,
        market_quotes,
        initial_guess,
        vasicek_bounds);

    EXPECT_TRUE(result.converged);
    EXPECT_LT(result.root_mean_squared_error, 1.0e-7);

    EXPECT_NEAR(
        result.parameters.mean_reversion_rate,
        true_parameters.mean_reversion_rate,
        1.0e-3);

    EXPECT_NEAR(
        result.parameters.long_run_rate,
        true_parameters.long_run_rate,
        1.0e-3);

    EXPECT_NEAR(
        result.parameters.volatility,
        true_parameters.volatility,
        1.0e-3);
}

TEST(
    InterestRateDerivativeCalibrationTest,
    CalibratesCIRToSyntheticSwaptionPrices)
{
    const CIRParameters true_parameters{
        1.5, 0.05, 0.12
    };

    const auto market_quotes =
        make_cir_quotes(true_parameters);

    const CIRParameters initial_guess{
        1.0, 0.07, 0.08
    };

    const auto result = calibrate_cir_swaptions(
        initial_rate,
        market_quotes,
        initial_guess,
        cir_bounds);

    EXPECT_TRUE(result.converged);
    EXPECT_LT(result.root_mean_squared_error, 1.0e-7);

    EXPECT_NEAR(
        result.parameters.mean_reversion_rate,
        true_parameters.mean_reversion_rate,
        1.0e-2);

    EXPECT_NEAR(
        result.parameters.long_run_rate,
        true_parameters.long_run_rate,
        1.0e-3);

    EXPECT_NEAR(
        result.parameters.volatility,
        true_parameters.volatility,
        1.0e-3);
}

TEST(
    InterestRateDerivativeCalibrationTest,
    RejectsInsufficientSwaptionQuotes)
{
    const std::vector<SwaptionMarketQuote> quotes{
        {1.0, {2.0, 3.0}, 0.04, notional,
         SwaptionType::Payer, 1000.0},
        {2.0, {3.0, 4.0}, 0.04, notional,
         SwaptionType::Receiver, 1000.0}
    };

    EXPECT_THROW(
        calibrate_vasicek_swaptions(
            initial_rate,
            quotes,
            {0.6, 0.08, 0.03},
            vasicek_bounds),
        std::invalid_argument);
}

TEST(
    InterestRateDerivativeCalibrationTest,
    RejectsInvalidSwaptionExpiry)
{
    auto quotes = make_vasicek_quotes({0.6, 0.08, 0.03});
    quotes[0].expiry = -1.0;

    EXPECT_THROW(
        calibrate_vasicek_swaptions(
            initial_rate,
            quotes,
            {0.6, 0.08, 0.03},
            vasicek_bounds),
        std::invalid_argument);
}

TEST(
    InterestRateDerivativeCalibrationTest,
    RejectsInvalidSwaptionPaymentSchedule)
{
    auto quotes = make_vasicek_quotes({0.6, 0.08, 0.03});
    quotes[0].payment_times = {2.0, 2.0, 3.0};

    EXPECT_THROW(
        calibrate_vasicek_swaptions(
            initial_rate,
            quotes,
            {0.6, 0.08, 0.03},
            vasicek_bounds),
        std::invalid_argument);
}

TEST(
    InterestRateDerivativeCalibrationTest,
    RejectsNegativeInitialCIRRate)
{
    const auto quotes = make_cir_quotes({1.5, 0.05, 0.12});

    EXPECT_THROW(
        calibrate_cir_swaptions(
            -0.01,
            quotes,
            {1.5, 0.05, 0.12},
            cir_bounds),
        std::invalid_argument);
}

TEST(
    InterestRateDerivativeCalibrationTest,
    AllowsNegativeVasicekLongRunRateBounds)
{
    const VasicekCalibrationBounds bounds{
        0.1, 1.5,
        -0.05, 0.15,
        0.005, 0.08
    };

    const auto quotes = make_vasicek_quotes({0.6, 0.08, 0.03});

    EXPECT_NO_THROW(
        calibrate_vasicek_swaptions(
            initial_rate,
            quotes,
            {0.6, 0.08, 0.03},
            bounds));
}

TEST(
    InterestRateDerivativeCalibrationTest,
    RejectsNonPositiveCIRLongRunRateBounds)
{
    const CIRCalibrationBounds bounds{
        0.3, 3.0,
        0.0, 0.10,
        0.03, 0.25
    };

    const auto quotes = make_cir_quotes({1.5, 0.05, 0.12});

    EXPECT_THROW(
        calibrate_cir_swaptions(
            initial_rate,
            quotes,
            {1.5, 0.05, 0.12},
            bounds),
        std::invalid_argument);
}

