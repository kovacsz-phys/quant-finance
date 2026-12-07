#include "quant/bond_risk.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <vector>

namespace quant {
namespace {

TEST(BondRiskTest, PricesSingleCashFlow)
{
    const std::vector<BondCashFlow> cash_flows{
        {2.0, 100.0}
    };

    const double expected = 100.0 * std::exp(-0.05 * 2.0);

    EXPECT_NEAR(
        bond_price_from_yield(cash_flows, 0.05),
        expected,
        1.0e-12
    );
}

TEST(BondRiskTest, PricesCouponBond)
{
    const std::vector<BondCashFlow> cash_flows{
        {1.0, 5.0},
        {2.0, 5.0},
        {3.0, 105.0}
    };

    const double expected =
        5.0 * std::exp(-0.04)
        + 5.0 * std::exp(-0.08)
        + 105.0 * std::exp(-0.12);

    EXPECT_NEAR(
        bond_price_from_yield(cash_flows, 0.04),
        expected,
        1.0e-12
    );
}

TEST(BondRiskTest, AllowsNegativeYield)
{
    const std::vector<BondCashFlow> cash_flows{
        {2.0, 100.0}
    };

    EXPECT_NEAR(
        bond_price_from_yield(cash_flows, -0.01),
        100.0 * std::exp(0.02),
        1.0e-12
    );
}

TEST(BondRiskTest, CalculatesZeroCouponMacaulayDuration)
{
    const std::vector<BondCashFlow> cash_flows{
        {5.0, 100.0}
    };

    EXPECT_NEAR(
        macaulay_duration(cash_flows, 0.05),
        5.0,
        1.0e-12
    );
}

TEST(BondRiskTest, CalculatesCouponBondMacaulayDuration)
{
    const std::vector<BondCashFlow> cash_flows{
        {1.0, 5.0},
        {2.0, 5.0},
        {3.0, 105.0}
    };

    const double pv1 = 5.0 * std::exp(-0.04);
    const double pv2 = 5.0 * std::exp(-0.08);
    const double pv3 = 105.0 * std::exp(-0.12);
    const double price = pv1 + pv2 + pv3;

    const double expected =
        (pv1 + 2.0 * pv2 + 3.0 * pv3) / price;

    EXPECT_NEAR(
        macaulay_duration(cash_flows, 0.04),
        expected,
        1.0e-12
    );
}

TEST(BondRiskTest, ModifiedDurationEqualsMacaulayDuration)
{
    const std::vector<BondCashFlow> cash_flows{
        {1.0, 5.0},
        {2.0, 5.0},
        {3.0, 105.0}
    };

    EXPECT_NEAR(
        modified_duration(cash_flows, 0.04),
        macaulay_duration(cash_flows, 0.04),
        1.0e-12
    );
}

TEST(BondRiskTest, CalculatesZeroCouponConvexity)
{
    const std::vector<BondCashFlow> cash_flows{
        {4.0, 100.0}
    };

    EXPECT_NEAR(
        bond_convexity(cash_flows, 0.05),
        16.0,
        1.0e-12
    );
}

TEST(BondRiskTest, CalculatesCouponBondConvexity)
{
    const std::vector<BondCashFlow> cash_flows{
        {1.0, 5.0},
        {2.0, 5.0},
        {3.0, 105.0}
    };

    const double pv1 = 5.0 * std::exp(-0.04);
    const double pv2 = 5.0 * std::exp(-0.08);
    const double pv3 = 105.0 * std::exp(-0.12);
    const double price = pv1 + pv2 + pv3;

    const double expected =
        (pv1 + 4.0 * pv2 + 9.0 * pv3) / price;

    EXPECT_NEAR(
        bond_convexity(cash_flows, 0.04),
        expected,
        1.0e-12
    );
}

TEST(BondRiskTest, RejectsEmptyCashFlows)
{
    const std::vector<BondCashFlow> cash_flows;

    EXPECT_THROW(
        bond_price_from_yield(cash_flows, 0.05),
        std::invalid_argument
    );

    EXPECT_THROW(
        macaulay_duration(cash_flows, 0.05),
        std::invalid_argument
    );

    EXPECT_THROW(
        bond_convexity(cash_flows, 0.05),
        std::invalid_argument
    );
}

TEST(BondRiskTest, RejectsNegativeCashFlowTime)
{
    const std::vector<BondCashFlow> cash_flows{
        {-1.0, 100.0}
    };

    EXPECT_THROW(
        bond_price_from_yield(cash_flows, 0.05),
        std::invalid_argument
    );
}

TEST(BondRiskTest, RejectsNonFiniteCashFlowTime)
{
    const std::vector<BondCashFlow> cash_flows{
        {std::numeric_limits<double>::infinity(), 100.0}
    };

    EXPECT_THROW(
        bond_price_from_yield(cash_flows, 0.05),
        std::invalid_argument
    );
}

TEST(BondRiskTest, RejectsNegativeCashFlowAmount)
{
    const std::vector<BondCashFlow> cash_flows{
        {1.0, -100.0}
    };

    EXPECT_THROW(
        bond_price_from_yield(cash_flows, 0.05),
        std::invalid_argument
    );
}

TEST(BondRiskTest, RejectsNonFiniteCashFlowAmount)
{
    const std::vector<BondCashFlow> cash_flows{
        {1.0, std::numeric_limits<double>::infinity()}
    };

    EXPECT_THROW(
        bond_price_from_yield(cash_flows, 0.05),
        std::invalid_argument
    );
}

TEST(BondRiskTest, RejectsNonFiniteYield)
{
    const std::vector<BondCashFlow> cash_flows{
        {1.0, 100.0}
    };

    EXPECT_THROW(
        bond_price_from_yield(
            cash_flows,
            std::numeric_limits<double>::infinity()
        ),
        std::invalid_argument
    );

    EXPECT_THROW(
        macaulay_duration(
            cash_flows,
            std::numeric_limits<double>::quiet_NaN()
        ),
        std::invalid_argument
    );
}

TEST(BondRiskTest, RejectsZeroPriceFromZeroCashFlows)
{
    const std::vector<BondCashFlow> cash_flows{
        {1.0, 0.0},
        {2.0, 0.0}
    };

    EXPECT_THROW(
        bond_price_from_yield(cash_flows, 0.05),
        std::overflow_error
    );
}

TEST(BondRiskTest, DetectsOverflowInBondPrice)
{
    const std::vector<BondCashFlow> cash_flows{
        {1000.0, 100.0}
    };

    EXPECT_THROW(
        bond_price_from_yield(cash_flows, -1000.0),
        std::overflow_error
    );
}

} // namespace
} // namespace quant
