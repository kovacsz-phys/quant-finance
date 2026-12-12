#pragma once

#include "quant/swaption_volatility_curve_vomma.hpp"

namespace quant {

struct SwaptionVolatilityCurveSpeedOptions {
    double volatility_bump_size = 1.0e-2;
};

struct SwaptionVolatilityCurveSpeedResult {
    double price;

    // Normalized fifth derivative for a parallel volatility shift.
    double parallel_speed;

    // Normalized fifth derivative for each individual node,
    // returned in the original input-node order.
    std::vector<double> key_rate_speeds;
};

// Calculate normalized key-rate and parallel volatility-curve speed
// using a seven-point central finite-difference stencil.
SwaptionVolatilityCurveSpeedResult swaption_volatility_curve_speed(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& volatility_curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionVolatilityCurveSpeedOptions& options = {});

} // namespace quant
