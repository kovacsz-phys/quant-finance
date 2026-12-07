#pragma once

#include <vector>

namespace quant {

struct BondCashFlow {
    double time;
    double amount;
};

// Calculate the present value of bond cash flows using
// continuously compounded yield.
double bond_price_from_yield(
    const std::vector<BondCashFlow>& cash_flows,
    double yield
);

// Macaulay duration under continuous compounding.
double macaulay_duration(
    const std::vector<BondCashFlow>& cash_flows,
    double yield
);

// Modified duration under continuous compounding.
// Equal to Macaulay duration in this convention.
double modified_duration(
    const std::vector<BondCashFlow>& cash_flows,
    double yield
);

// Convexity under continuous compounding:
// C = (1/P) * sum(t_i^2 * CF_i * exp(-y*t_i)).
double bond_convexity(
    const std::vector<BondCashFlow>& cash_flows,
    double yield
);

} // namespace quant
