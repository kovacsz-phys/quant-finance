#pragma once

#include "quant/swaption_curve_risk.hpp"

#include <vector>

namespace quant {

struct SwaptionVolatilityCurve {
    std::vector<double> maturities;
    std::vector<double> volatilities;
};

struct SwaptionVolatilityCurveVommaOptions {
    double volatility_bump_size = 1.0e-4;
};

struct SwaptionVolatilityCurveVommaResult {
    double price;

    // Normalized second derivative for a parallel shift of all
    // volatility-curve nodes.
    double parallel_vomma;

    // Normalized second derivative for each individual volatility
    // node, returned in the original input-node order.
    std::vector<double> key_rate_vommas;
};

// Interpolate volatility linearly in maturity, with flat extrapolation.
// Calculate normalized key-rate and parallel volatility-curve vomma
// using three-point central finite differences.
SwaptionVolatilityCurveVommaResult swaption_volatility_curve_vomma(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& volatility_curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionVolatilityCurveVommaOptions& options = {});

} // namespace quant
