#include "quant/bond_options.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace quant {
namespace {

TEST(VasicekBondOptionsTest, PricesCallAndPut)
{
    const VasicekParameters p{0.15, 0.05, 0.02};

    const double call =
        vasicek_zero_coupon_bond_call_price(0.04, 1.0, 5.0, 0.80, p);
    const double put =
        vasicek_zero_coupon_bond_put_price(0.04, 1.0, 5.0, 0.80, p);

    EXPECT_TRUE(std::isfinite(call));
    EXPECT_TRUE(std::isfinite(put));
    EXPECT_GE(call, 0.0);
    EXPECT_GE(put, 0.0);
}

TEST(VasicekBondOptionsTest, SatisfiesPutCallParity)
{
    const VasicekParameters p{0.15, 0.05, 0.02};
    const double call =
        vasicek_zero_coupon_bond_call_price(0.04, 1.0, 5.0, 0.80, p);
    const double put =
        vasicek_zero_coupon_bond_put_price(0.04, 1.0, 5.0, 0.80, p);

    const double p1 = vasicek_zero_coupon_bond_price(0.04, 1.0, p);
    const double p5 = vasicek_zero_coupon_bond_price(0.04, 5.0, p);

    EXPECT_NEAR(call - put, p5 - 0.80 * p1, 1.0e-12);
}

TEST(VasicekBondOptionsTest, HandlesZeroVolatility)
{
    const VasicekParameters p{0.15, 0.05, 0.0};
    const double p1 = vasicek_zero_coupon_bond_price(0.04, 1.0, p);
    const double p5 = vasicek_zero_coupon_bond_price(0.04, 5.0, p);
    const double intrinsic = p5 - 0.80 * p1;

    EXPECT_NEAR(
        vasicek_zero_coupon_bond_call_price(0.04, 1.0, 5.0, 0.80, p),
        std::max(0.0, intrinsic), 1.0e-12);

    EXPECT_NEAR(
        vasicek_zero_coupon_bond_put_price(0.04, 1.0, 5.0, 0.80, p),
        std::max(0.0, -intrinsic), 1.0e-12);
}

TEST(VasicekBondOptionsTest, HandlesZeroOptionExpiry)
{
    const VasicekParameters p{0.15, 0.05, 0.02};
    const double bond = vasicek_zero_coupon_bond_price(0.04, 5.0, p);

    EXPECT_NEAR(
        vasicek_zero_coupon_bond_call_price(0.04, 0.0, 5.0, 0.80, p),
        std::max(0.0, bond - 0.80), 1.0e-12);

    EXPECT_NEAR(
        vasicek_zero_coupon_bond_put_price(0.04, 0.0, 5.0, 0.80, p),
        std::max(0.0, 0.80 - bond), 1.0e-12);
}

TEST(VasicekBondOptionsTest, RejectsInvalidInputs)
{
    const VasicekParameters p{0.15, 0.05, 0.02};

    EXPECT_THROW(
        vasicek_zero_coupon_bond_call_price(0.04, 1.0, 5.0, 0.0, p),
        std::invalid_argument);

    EXPECT_THROW(
        vasicek_zero_coupon_bond_put_price(0.04, 2.0, 2.0, 0.80, p),
        std::invalid_argument);
}

TEST(CIRBondOptionsTest, MatchesReferenceCallPrice)
{
    const CIRParameters p{0.6, 0.05, 0.12};

    const double call =
        cir_zero_coupon_bond_call_price(0.04, 1.0, 5.0, 0.80, p);

    EXPECT_NEAR(call, 0.02816526205543679, 1.0e-10);
}

TEST(CIRBondOptionsTest, MatchesReferencePutPrice)
{
    const CIRParameters p{0.6, 0.05, 0.12};

    const double put =
        cir_zero_coupon_bond_put_price(0.04, 1.0, 5.0, 0.80, p);

    EXPECT_NEAR(put, 0.00181979254355169, 1.0e-10);
}

TEST(CIRBondOptionsTest, SatisfiesPutCallParity)
{
    const CIRParameters p{0.6, 0.05, 0.12};

    const double call =
        cir_zero_coupon_bond_call_price(0.04, 1.0, 5.0, 0.80, p);
    const double put =
        cir_zero_coupon_bond_put_price(0.04, 1.0, 5.0, 0.80, p);

    const double p1 = cir_zero_coupon_bond_price(0.04, 1.0, p);
    const double p5 = cir_zero_coupon_bond_price(0.04, 5.0, p);

    EXPECT_NEAR(call - put, p5 - 0.80 * p1, 1.0e-10);
}

TEST(CIRBondOptionsTest, HandlesZeroVolatility)
{
    const CIRParameters p{0.6, 0.05, 0.0};
    const double p1 = cir_zero_coupon_bond_price(0.04, 1.0, p);
    const double p5 = cir_zero_coupon_bond_price(0.04, 5.0, p);
    const double intrinsic = p5 - 0.80 * p1;

    EXPECT_NEAR(
        cir_zero_coupon_bond_call_price(0.04, 1.0, 5.0, 0.80, p),
        std::max(0.0, intrinsic), 1.0e-12);

    EXPECT_NEAR(
        cir_zero_coupon_bond_put_price(0.04, 1.0, 5.0, 0.80, p),
        std::max(0.0, -intrinsic), 1.0e-12);
}

TEST(CIRBondOptionsTest, HandlesZeroOptionExpiry)
{
    const CIRParameters p{0.6, 0.05, 0.12};
    const double bond = cir_zero_coupon_bond_price(0.04, 5.0, p);

    EXPECT_NEAR(
        cir_zero_coupon_bond_call_price(0.04, 0.0, 5.0, 0.80, p),
        std::max(0.0, bond - 0.80), 1.0e-12);

    EXPECT_NEAR(
        cir_zero_coupon_bond_put_price(0.04, 0.0, 5.0, 0.80, p),
        std::max(0.0, 0.80 - bond), 1.0e-12);
}

TEST(CIRBondOptionsTest, RejectsInvalidInputs)
{
    const CIRParameters p{0.6, 0.05, 0.12};

    EXPECT_THROW(
        cir_zero_coupon_bond_call_price(0.04, 1.0, 5.0, 0.0, p),
        std::invalid_argument);

    EXPECT_THROW(
        cir_zero_coupon_bond_put_price(0.04, 2.0, 2.0, 0.80, p),
        std::invalid_argument);

    EXPECT_THROW(
        cir_zero_coupon_bond_call_price(-0.01, 1.0, 5.0, 0.80, p),
        std::invalid_argument);
}

} // namespace
} // namespace quant
