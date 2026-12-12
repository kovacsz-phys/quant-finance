#pragma once

#include "quant/interest_rate_calibration.hpp"
#include "quant/interest_rate_derivative_calibration.hpp"

#include <vector>

namespace quant {

enum class SwaptionVolatilityType {
    Normal,
    Lognormal
};

struct SwaptionCurveRiskQuote {
    double expiry;
    std::vector<double> payment_times;
    double fixed_rate;
    double notional;
    SwaptionType type;
    double volatility;
    SwaptionVolatilityType volatility_type;
};

struct SwaptionCurveRiskResult {
    double price;

    // Signed change in price for a parallel +1 bp curve shift.
    double parallel_dv01;

    // Signed price changes for +1 bp localized shifts at each
    // corresponding curve maturity.
    std::vector<double> key_rate_dv01;
};

struct SwaptionCurveRiskOptions {
    double bump_size = 1.0e-4;
};

// Discount factor from a continuously compounded zero-yield curve.
// Linear interpolation of zero rates and flat zero-rate extrapolation.
double discount_factor_from_curve(
    const ZeroCouponYieldCurve& curve,
    double maturity);

// Price a European payer or receiver swaption using a market curve
// and either Black (lognormal) or Bachelier (normal) volatility.
double price_swaption_from_curve(
    const ZeroCouponYieldCurve& curve,
    const SwaptionCurveRiskQuote& quote);

// Calculate parallel and key-rate DV01 using central finite differences.
SwaptionCurveRiskResult swaption_curve_risk(
    const ZeroCouponYieldCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionCurveRiskOptions& options = {});

} // namespace quant
