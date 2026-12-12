#pragma once

#include "quant/swaption_curve_risk.hpp"

#include <vector>

namespace quant {

struct SwaptionCurveCrossVannaOptions {
    double curve_bump_size = 1.0e-4;
    double volatility_bump_size = 1.0e-4;
};

struct SwaptionCurveCrossVannaResult {
    double price;

    // Normalized cross-vanna for a parallel curve shift.
    double parallel_cross_vanna;

    // Normalized cross-vanna for each curve node, in original
    // curve-node order.
    std::vector<double> key_rate_cross_vannas;
};

// Calculate normalized curve/volatility cross-vanna using
// four-point central finite differences.
SwaptionCurveCrossVannaResult swaption_curve_cross_vanna(
    const ZeroCouponYieldCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionCurveCrossVannaOptions& options = {});

} // namespace quant
