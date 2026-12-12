#pragma once

#include "quant/swaption_volatility_curve_vomma.hpp"

namespace quant {

struct SwaptionVolatilityCurveUltimaOptions {
    double volatility_bump_size = 1.0e-3;
};

struct SwaptionVolatilityCurveUltimaResult {
    double price;

    // Normalized third derivative for a parallel volatility shift.
    double parallel_ultima;

    // Normalized third derivative for each individual node,
    // returned in the original input-node order.
    std::vector<double> key_rate_ultimas;
};

// Calculate normalized key-rate and parallel volatility-curve ultima
// using a five-point central finite-difference stencil.
SwaptionVolatilityCurveUltimaResult swaption_volatility_curve_ultima(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& volatility_curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionVolatilityCurveUltimaOptions& options = {});

} // namespace quant
