#pragma once

#include "quant/swaption_curve_risk.hpp"

#include <vector>

namespace quant {

struct SwaptionCurveConvexityResult {
    double price;

    // Parallel effective convexity, expressed in years squared.
    double parallel_effective_convexity;

    // Key-rate effective convexities in original curve-node order.
    std::vector<double> key_rate_effective_convexities;
};

// Calculate parallel and key-rate effective convexities using
// central second differences. The bump size is inherited from
// SwaptionCurveRiskOptions.
SwaptionCurveConvexityResult swaption_curve_convexity(
    const ZeroCouponYieldCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionCurveRiskOptions& options = {});

} // namespace quant
