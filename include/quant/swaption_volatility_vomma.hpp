#pragma once

#include "quant/swaption_curve_risk.hpp"

namespace quant {

struct SwaptionVolatilityVommaOptions {
    double volatility_bump_size = 1.0e-4;
};

struct SwaptionVolatilityVommaResult {
    double price;
    double normalized_vomma;
};

// Calculate normalized swaption volatility vomma using
// a three-point central finite difference.
SwaptionVolatilityVommaResult swaption_volatility_vomma(
    const ZeroCouponYieldCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionVolatilityVommaOptions& options = {});

} // namespace quant
