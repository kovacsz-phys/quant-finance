#pragma once

#include "quant/bond_risk.hpp"

#include <vector>

namespace quant {

struct BondPosition {
    std::vector<BondCashFlow> cash_flows;
    double quantity = 1.0;
};

// Total market value of all bond positions.
double bond_portfolio_price(
    const std::vector<BondPosition>& positions,
    double yield
);

// Market-value-weighted portfolio duration.
double bond_portfolio_duration(
    const std::vector<BondPosition>& positions,
    double yield
);

// Market-value-weighted portfolio convexity.
double bond_portfolio_convexity(
    const std::vector<BondPosition>& positions,
    double yield
);

} // namespace quant
