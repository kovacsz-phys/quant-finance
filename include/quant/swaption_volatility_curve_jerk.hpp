#pragma once

#include "quant/swaption_volatility_curve_vomma.hpp"

namespace quant {

struct SwaptionVolatilityCurveJerkOptions {
    double volatility_bump_size = 1.0e-2;
};

struct SwaptionVolatilityCurveJerkResult {
    double price;

    // Normalized sixth derivative for a parallel volatility shift.
    double parallel_jerk;

    // Normalized sixth derivative for each individual node,
    // returned in the original input-node order.
    std::vector<double> key_rate_jerks;
};

// Calculate normalized key-rate and parallel volatility-curve jerk
// using a seven-point central finite-difference stencil.
SwaptionVolatilityCurveJerkResult swaption_volatility_curve_jerk(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& volatility_curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionVolatilityCurveJerkOptions& options = {});

} // namespace quant
