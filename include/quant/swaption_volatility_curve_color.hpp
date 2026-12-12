#pragma once

#include "quant/swaption_volatility_curve_vomma.hpp"

namespace quant {

struct SwaptionVolatilityCurveColorOptions {
    double volatility_bump_size = 1.0e-2;
};

struct SwaptionVolatilityCurveColorResult {
    double price;
    double parallel_color;
    std::vector<double> key_rate_colors;
};

SwaptionVolatilityCurveColorResult swaption_volatility_curve_color(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& volatility_curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionVolatilityCurveColorOptions& options = {});

} // namespace quant
