#include "quant/coupon_bond_options.hpp"

#include "quant/bond_options.hpp"

#include <gtest/gtest.h>

#include <algorithm>


#include <cmath>
#include <stdexcept>
#include <vector>

namespace quant {
namespace {

const VasicekParameters parameters{0.15, 0.05, 0.02};

const std::vector<double> payment_times{2.0, 3.0, 4.0, 5.0};
const std::vector<double> cash_flows{5.0, 5.0, 5.0, 105.0};

TEST(VasicekCouponBondOptionsTest, PricesCallAndPut)
{
    const double call = vasicek_coupon_bond_call_price(
        0.04, 1.0, payment_times, cash_flows, 100.0, parameters);

    const double put = vasicek_coupon_bond_put_price(
        0.04, 1.0, payment_times, cash_flows, 100.0, parameters);

    EXPECT_TRUE(std::isfinite(call));
    EXPECT_TRUE(std::isfinite(put));
    EXPECT_GE(call, 0.0);
    EXPECT_GE(put, 0.0);
}

TEST(VasicekCouponBondOptionsTest, SatisfiesPutCallParity)
{
    const double call = vasicek_coupon_bond_call_price(
        0.04, 1.0, payment_times, cash_flows, 100.0, parameters);

    const double put = vasicek_coupon_bond_put_price(
        0.04, 1.0, payment_times, cash_flows, 100.0, parameters);

    double bond_value = 0.0;

    for (std::size_t i = 0; i < payment_times.size(); ++i) {
        bond_value += cash_flows[i] *
            vasicek_zero_coupon_bond_price(
                0.04, payment_times[i], parameters);
    }

    const double discount_to_expiry =
        vasicek_zero_coupon_bond_price(0.04, 1.0, parameters);

    EXPECT_NEAR(
        call - put,
        bond_value - 100.0 * discount_to_expiry,
        1.0e-10);
}

TEST(VasicekCouponBondOptionsTest, MatchesZeroCouponOptionsForSinglePayment)
{
    const std::vector<double> maturity{5.0};
    const std::vector<double> principal{100.0};
    constexpr double strike = 80.0;

    EXPECT_NEAR(
        vasicek_coupon_bond_call_price(
            0.04, 1.0, maturity, principal, strike, parameters),
        100.0 * vasicek_zero_coupon_bond_call_price(
            0.04, 1.0, 5.0, strike / 100.0, parameters),
        1.0e-10);

    EXPECT_NEAR(
        vasicek_coupon_bond_put_price(
            0.04, 1.0, maturity, principal, strike, parameters),
        100.0 * vasicek_zero_coupon_bond_put_price(
            0.04, 1.0, 5.0, strike / 100.0, parameters),
        1.0e-10);
}

TEST(VasicekCouponBondOptionsTest, HandlesZeroOptionExpiry)
{
    const double bond_value =
        cash_flows[0] * vasicek_zero_coupon_bond_price(
            0.04, payment_times[0], parameters) +
        cash_flows[1] * vasicek_zero_coupon_bond_price(
            0.04, payment_times[1], parameters) +
        cash_flows[2] * vasicek_zero_coupon_bond_price(
            0.04, payment_times[2], parameters) +
        cash_flows[3] * vasicek_zero_coupon_bond_price(
            0.04, payment_times[3], parameters);

    const double call = vasicek_coupon_bond_call_price(
        0.04, 0.0, payment_times, cash_flows, 100.0, parameters);

    const double put = vasicek_coupon_bond_put_price(
        0.04, 0.0, payment_times, cash_flows, 100.0, parameters);

    EXPECT_NEAR(call, std::max(0.0, bond_value - 100.0), 1.0e-10);
    EXPECT_NEAR(put, std::max(0.0, 100.0 - bond_value), 1.0e-10);
}

TEST(VasicekCouponBondOptionsTest, RejectsInvalidInputs)
{
    EXPECT_THROW(
        vasicek_coupon_bond_call_price(
            0.04, 1.0, {}, {}, 100.0, parameters),
        std::invalid_argument);

    EXPECT_THROW(
        vasicek_coupon_bond_call_price(
            0.04, 1.0, {2.0, 3.0}, {5.0, 0.0},
            100.0, parameters),
        std::invalid_argument);

    EXPECT_THROW(
        vasicek_coupon_bond_put_price(
            0.04, 1.0, {3.0, 2.0}, {5.0, 105.0},
            100.0, parameters),
        std::invalid_argument);

    EXPECT_THROW(
        vasicek_coupon_bond_call_price(
            0.04, 2.0, {2.0}, {100.0},
            100.0, parameters),
        std::invalid_argument);
}


const CIRParameters cir_parameters{0.6, 0.05, 0.12};

TEST(CIRCouponBondOptionsTest, PricesCallAndPut)
{
    const double call = cir_coupon_bond_call_price(
        0.04, 1.0, payment_times, cash_flows, 100.0, cir_parameters);
    const double put = cir_coupon_bond_put_price(
        0.04, 1.0, payment_times, cash_flows, 100.0, cir_parameters);

    EXPECT_TRUE(std::isfinite(call));
    EXPECT_TRUE(std::isfinite(put));
    EXPECT_GE(call, 0.0);
    EXPECT_GE(put, 0.0);
}

TEST(CIRCouponBondOptionsTest, SatisfiesPutCallParity)
{
    const double call = cir_coupon_bond_call_price(
        0.04, 1.0, payment_times, cash_flows, 100.0, cir_parameters);
    const double put = cir_coupon_bond_put_price(
        0.04, 1.0, payment_times, cash_flows, 100.0, cir_parameters);

    double bond_value = 0.0;
    for (std::size_t i = 0; i < payment_times.size(); ++i) {
        bond_value += cash_flows[i] *
            cir_zero_coupon_bond_price(
                0.04, payment_times[i], cir_parameters);
    }

    const double discount_to_expiry =
        cir_zero_coupon_bond_price(0.04, 1.0, cir_parameters);

    EXPECT_NEAR(
        call - put,
        bond_value - 100.0 * discount_to_expiry,
        1.0e-9);
}

TEST(CIRCouponBondOptionsTest, MatchesZeroCouponOptionsForSinglePayment)
{
    const std::vector<double> maturity{5.0};
    const std::vector<double> principal{100.0};
    constexpr double strike = 80.0;

    EXPECT_NEAR(
        cir_coupon_bond_call_price(
            0.04, 1.0, maturity, principal, strike, cir_parameters),
        100.0 * cir_zero_coupon_bond_call_price(
            0.04, 1.0, 5.0, strike / 100.0, cir_parameters),
        1.0e-9);

    EXPECT_NEAR(
        cir_coupon_bond_put_price(
            0.04, 1.0, maturity, principal, strike, cir_parameters),
        100.0 * cir_zero_coupon_bond_put_price(
            0.04, 1.0, 5.0, strike / 100.0, cir_parameters),
        1.0e-9);
}

TEST(CIRCouponBondOptionsTest, HandlesZeroOptionExpiry)
{
    double bond_value = 0.0;
    for (std::size_t i = 0; i < payment_times.size(); ++i) {
        bond_value += cash_flows[i] *
            cir_zero_coupon_bond_price(
                0.04, payment_times[i], cir_parameters);
    }

    const double call = cir_coupon_bond_call_price(
        0.04, 0.0, payment_times, cash_flows, 100.0, cir_parameters);
    const double put = cir_coupon_bond_put_price(
        0.04, 0.0, payment_times, cash_flows, 100.0, cir_parameters);

    EXPECT_NEAR(call, std::max(0.0, bond_value - 100.0), 1.0e-9);
    EXPECT_NEAR(put, std::max(0.0, 100.0 - bond_value), 1.0e-9);
}

TEST(CIRCouponBondOptionsTest, HandlesStrikeAboveMaximumBondValue)
{
    constexpr double strike = 1000.0;
    constexpr double initial_rate = 0.04;
    constexpr double expiry = 1.0;

    double current_bond_value = 0.0;
    for (std::size_t i = 0; i < payment_times.size(); ++i) {
        current_bond_value += cash_flows[i] *
            cir_zero_coupon_bond_price(
                initial_rate, payment_times[i], cir_parameters);
    }

    const double discount_to_expiry =
        cir_zero_coupon_bond_price(
            initial_rate, expiry, cir_parameters);

    const double call = cir_coupon_bond_call_price(
        initial_rate, expiry, payment_times, cash_flows,
        strike, cir_parameters);
    const double put = cir_coupon_bond_put_price(
        initial_rate, expiry, payment_times, cash_flows,
        strike, cir_parameters);

    EXPECT_DOUBLE_EQ(call, 0.0);
    EXPECT_NEAR(
        put,
        strike * discount_to_expiry - current_bond_value,
        1.0e-9);
}

TEST(CIRCouponBondOptionsTest, RejectsInvalidInputs)
{
    EXPECT_THROW(
        cir_coupon_bond_call_price(
            -0.01, 1.0, payment_times, cash_flows,
            100.0, cir_parameters),
        std::invalid_argument);

    EXPECT_THROW(
        cir_coupon_bond_call_price(
            0.04, 1.0, {}, {}, 100.0, cir_parameters),
        std::invalid_argument);

    EXPECT_THROW(
        cir_coupon_bond_call_price(
            0.04, 1.0, {2.0, 3.0}, {5.0, 0.0},
            100.0, cir_parameters),
        std::invalid_argument);

    EXPECT_THROW(
        cir_coupon_bond_put_price(
            0.04, 1.0, {3.0, 2.0}, {5.0, 105.0},
            100.0, cir_parameters),
        std::invalid_argument);
}

} // namespace
} // namespace quant
