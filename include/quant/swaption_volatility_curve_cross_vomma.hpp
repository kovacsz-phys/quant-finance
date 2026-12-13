#pragma once

#include "quant/swaption_volatility_curve_vomma.hpp"

#include <vector>

namespace quant {

struct SwaptionVolatilityCurveCrossVommaOptions {
    double volatility_bump_size = 1.0e-4;
};

struct SwaptionVolatilityCurveCrossVommaResult {
    double price;

    // Normalized second derivative for a simultaneous parallel shift.
    double parallel_vomma;

    // Full normalized Hessian, indexed by original input-node order.
    // Diagonal entries are key-rate vommas; off-diagonal entries
    // are mixed cross-vommas.
    std::vector<std::vector<double>> cross_vommas;
};

SwaptionVolatilityCurveCrossVommaResult
swaption_volatility_curve_cross_vomma(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& volatility_curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionVolatilityCurveCrossVommaOptions& options = {});

} // namespace quant
