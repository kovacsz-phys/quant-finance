#pragma once

#include <functional>

namespace quant {

using ZeroCouponBondPricer = std::function<double(double)>;

// Continuously compounded zero-coupon yield:
// y(T) = -log(P(0,T)) / T.
double zero_coupon_yield(
    double maturity,
    double bond_price
);

// Continuously compounded forward rate over [T1,T2]:
// f(T1,T2) = -log(P(0,T2)/P(0,T1)) / (T2-T1).
double forward_rate(
    double start_maturity,
    double end_maturity,
    double start_bond_price,
    double end_bond_price
);

// Numerically calculate the instantaneous forward rate:
// f(0,T) = -d(log(P(0,T))) / dT.
//
// Uses a central finite difference for T > 0 and a
// second-order forward difference at T = 0.
double instantaneous_forward_rate(
    double maturity,
    const ZeroCouponBondPricer& bond_pricer,
    double finite_difference_step = 1.0e-5
);

} // namespace quant
