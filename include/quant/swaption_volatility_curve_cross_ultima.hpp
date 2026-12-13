#pragma once

#include "quant/swaption_volatility_curve_vomma.hpp"

#include <vector>

namespace quant {

struct SwaptionVolatilityCurveCrossUltimaOptions {
    double volatility_bump_size = 1.0e-3;
};

struct SwaptionVolatilityCurveCrossUltimaResult {
    double price;

    // Normalized third derivative for a simultaneous parallel shift.
    double parallel_ultima;

    // Full normalized third-order sensitivity tensor.
    // All three dimensions follow original input-node order.
    // The tensor is symmetric under index permutations.
    std::vector<std::vector<std::vector<double>>> cross_ultimas;
};

SwaptionVolatilityCurveCrossUltimaResult
swaption_volatility_curve_cross_ultima(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& volatility_curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionVolatilityCurveCrossUltimaOptions& options = {});

} // namespace quant
