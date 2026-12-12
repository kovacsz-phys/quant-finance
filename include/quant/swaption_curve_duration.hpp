#pragma once

#include "quant/swaption_curve_risk.hpp"

#include <vector>

namespace quant {

struct SwaptionCurveDurationResult {
    double price;

    // Parallel effective duration, expressed in years.
    double parallel_effective_duration;

    // Key-rate effective durations in the original curve-node order.
    std::vector<double> key_rate_effective_durations;
};

// Calculate parallel and key-rate effective durations.
// The bump size is inherited from SwaptionCurveRiskOptions.
SwaptionCurveDurationResult swaption_curve_duration(
    const ZeroCouponYieldCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionCurveRiskOptions& options = {});

} // namespace quant
