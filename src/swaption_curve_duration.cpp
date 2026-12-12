#include "quant/swaption_curve_duration.hpp"

#include <cmath>
#include <stdexcept>

namespace quant {

SwaptionCurveDurationResult swaption_curve_duration(
    const ZeroCouponYieldCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionCurveRiskOptions& options)
{
    const SwaptionCurveRiskResult risk =
        swaption_curve_risk(curve, quote, options);

    if (!std::isfinite(risk.price) || risk.price <= 0.0) {
        throw std::domain_error(
            "Effective duration requires a positive finite swaption price");
    }

    if (!std::isfinite(options.bump_size) ||
        options.bump_size <= 0.0) {
        throw std::invalid_argument(
            "Duration bump must be finite and positive");
    }

    const double normalization =
        risk.price * options.bump_size;

    if (!std::isfinite(normalization) || normalization <= 0.0) {
        throw std::overflow_error(
            "Invalid effective-duration normalization");
    }

    SwaptionCurveDurationResult result{};
    result.price = risk.price;

    result.parallel_effective_duration =
        -risk.parallel_dv01 / normalization;

    result.key_rate_effective_durations.resize(
        risk.key_rate_dv01.size());

    for (std::size_t i = 0;
         i < risk.key_rate_dv01.size(); ++i) {
        result.key_rate_effective_durations[i] =
            -risk.key_rate_dv01[i] / normalization;
    }

    return result;
}

} // namespace quant
