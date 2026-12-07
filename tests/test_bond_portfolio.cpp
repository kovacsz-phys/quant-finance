#include "quant/bond_portfolio.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <vector>

namespace quant {
namespace {

TEST(BondPortfolioTest, CalculatesSingleBondPortfolioPrice)
{
    const std::vector<BondPosition> positions{
        {{{2.0, 100.0}}, 3.0}
    };

    const double expected =
        3.0 * 100.0 * std::exp(-0.05 * 2.0);

    EXPECT_NEAR(
        bond_portfolio_price(positions, 0.05),
        expected,
        1.0e-12
    );
}

TEST(BondPortfolioTest, CalculatesMultipleBondPortfolioPrice)
{
    const std::vector<BondPosition> positions{
        {{{1.0, 5.0}, {2.0, 105.0}}, 2.0},
        {{{3.0, 110.0}}, 1.0}
    };

    const double bond1 =
        5.0 * std::exp(-0.04)
        + 105.0 * std::exp(-0.08);

    const double bond2 =
        110.0 * std::exp(-0.12);

    EXPECT_NEAR(
        bond_portfolio_price(positions, 0.04),
        2.0 * bond1 + bond2,
        1.0e-12
    );
}

TEST(BondPortfolioTest, CalculatesSingleBondPortfolioDuration)
{
    const std::vector<BondPosition> positions{
        {{{1.0, 5.0}, {2.0, 105.0}}, 4.0}
    };

    const std::vector<BondCashFlow> cash_flows{
        {1.0, 5.0},
        {2.0, 105.0}
    };

    EXPECT_NEAR(
        bond_portfolio_duration(positions, 0.04),
        macaulay_duration(cash_flows, 0.04),
        1.0e-12
    );
}

TEST(BondPortfolioTest, CalculatesWeightedPortfolioDuration)
{
    const std::vector<BondPosition> positions{
        {{{1.0, 100.0}}, 2.0},
        {{{3.0, 100.0}}, 1.0}
    };

    const double pv1 = 2.0 * 100.0 * std::exp(-0.05);
    const double pv2 = 100.0 * std::exp(-0.15);

    const double expected =
        (pv1 + 3.0 * pv2) / (pv1 + pv2);

    EXPECT_NEAR(
        bond_portfolio_duration(positions, 0.05),
        expected,
        1.0e-12
    );
}

TEST(BondPortfolioTest, CalculatesSingleBondPortfolioConvexity)
{
    const std::vector<BondPosition> positions{
        {{{4.0, 100.0}}, 5.0}
    };

    EXPECT_NEAR(
        bond_portfolio_convexity(positions, 0.05),
        16.0,
        1.0e-12
    );
}

TEST(BondPortfolioTest, CalculatesWeightedPortfolioConvexity)
{
    const std::vector<BondPosition> positions{
        {{{1.0, 100.0}}, 2.0},
        {{{3.0, 100.0}}, 1.0}
    };

    const double pv1 = 2.0 * 100.0 * std::exp(-0.05);
    const double pv2 = 100.0 * std::exp(-0.15);

    const double expected =
        (pv1 + 9.0 * pv2) / (pv1 + pv2);

    EXPECT_NEAR(
        bond_portfolio_convexity(positions, 0.05),
        expected,
        1.0e-12
    );
}

TEST(BondPortfolioTest, SupportsShortPositions)
{
    const std::vector<BondPosition> positions{
        {{{1.0, 100.0}}, 2.0},
        {{{2.0, 100.0}}, -0.5}
    };

    const double expected =
        2.0 * 100.0 * std::exp(-0.05)
        - 0.5 * 100.0 * std::exp(-0.10);

    EXPECT_NEAR(
        bond_portfolio_price(positions, 0.05),
        expected,
        1.0e-12
    );

    EXPECT_NEAR(
        bond_portfolio_duration(positions, 0.05),
        (
            2.0 * 100.0 * std::exp(-0.05)
            - 0.5 * 2.0 * 100.0 * std::exp(-0.10)
        ) / expected,
        1.0e-12
    );
}

TEST(BondPortfolioTest, RejectsEmptyPortfolio)
{
    const std::vector<BondPosition> positions;

    EXPECT_THROW(
        bond_portfolio_price(positions, 0.05),
        std::invalid_argument
    );

    EXPECT_THROW(
        bond_portfolio_duration(positions, 0.05),
        std::invalid_argument
    );

    EXPECT_THROW(
        bond_portfolio_convexity(positions, 0.05),
        std::invalid_argument
    );
}

TEST(BondPortfolioTest, RejectsPositionWithoutCashFlows)
{
    const std::vector<BondPosition> positions{
        {{}, 1.0}
    };

    EXPECT_THROW(
        bond_portfolio_price(positions, 0.05),
        std::invalid_argument
    );
}

TEST(BondPortfolioTest, RejectsNonFiniteQuantity)
{
    const std::vector<BondPosition> positions{
        {{{1.0, 100.0}}, std::numeric_limits<double>::infinity()}
    };

    EXPECT_THROW(
        bond_portfolio_price(positions, 0.05),
        std::invalid_argument
    );
}

TEST(BondPortfolioTest, AllowsZeroQuantity)
{
    const std::vector<BondPosition> positions{
        {{{1.0, 100.0}}, 0.0},
        {{{2.0, 100.0}}, 2.0}
    };

    EXPECT_NEAR(
        bond_portfolio_price(positions, 0.05),
        2.0 * 100.0 * std::exp(-0.10),
        1.0e-12
    );
}

TEST(BondPortfolioTest, RejectsZeroPortfolioValueForDuration)
{
    const std::vector<BondPosition> positions{
        {{{1.0, 100.0}}, 1.0},
        {{{1.0, 100.0}}, -1.0}
    };

    EXPECT_THROW(
        bond_portfolio_duration(positions, 0.05),
        std::domain_error
    );
}

TEST(BondPortfolioTest, RejectsZeroPortfolioValueForConvexity)
{
    const std::vector<BondPosition> positions{
        {{{1.0, 100.0}}, 1.0},
        {{{1.0, 100.0}}, -1.0}
    };

    EXPECT_THROW(
        bond_portfolio_convexity(positions, 0.05),
        std::domain_error
    );
}

TEST(BondPortfolioTest, RejectsNegativePortfolioValueForDuration)
{
    const std::vector<BondPosition> positions{
        {{{1.0, 100.0}}, -2.0},
        {{{2.0, 100.0}}, 1.0}
    };

    EXPECT_THROW(
        bond_portfolio_duration(positions, 0.05),
        std::domain_error
    );
}

TEST(BondPortfolioTest, RejectsPortfolioPriceOverflow)
{
    const std::vector<BondPosition> positions{
        {{{1.0, 100.0}}, std::numeric_limits<double>::max()}
    };

    EXPECT_THROW(
        bond_portfolio_price(positions, 0.05),
        std::overflow_error
    );
}

} // namespace
} // namespace quant
