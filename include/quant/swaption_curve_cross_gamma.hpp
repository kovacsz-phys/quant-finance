#pragma once

#include "quant/swaption_curve_risk.hpp"

#include <vector>

namespace quant {

struct SwaptionCurveCrossGammaResult {
    double price;

    // Parallel effective convexity, in years squared.
    double parallel_effective_convexity;

    // Full normalized key-rate gamma matrix, in original curve-node
    // order. Entry [i][j] is the sensitivity to nodes i and j.
    std::vector<std::vector<double>> key_rate_cross_gammas;
};

// Calculate the full key-rate cross-gamma matrix using central
// finite differences, together with parallel effective convexity.
SwaptionCurveCrossGammaResult swaption_curve_cross_gamma(
    const ZeroCouponYieldCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionCurveRiskOptions& options = {});

} // namespace quant
