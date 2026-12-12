#pragma once

#include "quant/interest_rate_calibration.hpp"

#include <vector>

namespace quant {

enum class SwaptionType
{
    Payer,
    Receiver
};

// European swaption market price and contractual terms.
// Payment times are measured from today, not from option expiry.
struct SwaptionMarketQuote
{
    double expiry;
    std::vector<double> payment_times;
    double fixed_rate;
    double notional;
    SwaptionType type;
    double market_price;
};

// Calibrate Vasicek parameters to European swaption prices.
InterestRateCalibrationResult<VasicekParameters>
calibrate_vasicek_swaptions(
    double initial_rate,
    const std::vector<SwaptionMarketQuote>& market_quotes,
    const VasicekParameters& initial_guess,
    const VasicekCalibrationBounds& bounds,
    const InterestRateCalibrationOptions& options = {}
);

// Calibrate CIR parameters to European swaption prices.
InterestRateCalibrationResult<CIRParameters>
calibrate_cir_swaptions(
    double initial_rate,
    const std::vector<SwaptionMarketQuote>& market_quotes,
    const CIRParameters& initial_guess,
    const CIRCalibrationBounds& bounds,
    const InterestRateCalibrationOptions& options = {}
);

} // namespace quant
