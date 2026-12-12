#pragma once

#include "quant/interest_rate_derivative_calibration.hpp"

namespace quant {

struct SwaptionSensitivityOptions {
    double mean_reversion_step = 1.0e-5;
    double long_run_rate_step = 1.0e-5;
    double volatility_step = 1.0e-5;
};

struct SwaptionModelSensitivities {
    double price;
    double mean_reversion_sensitivity;
    double long_run_rate_sensitivity;
    double volatility_sensitivity;
};

// Sensitivities are derivatives of the swaption price with respect to
// model parameters. They are not yield-curve DV01 measures.
//
// The quote's market_price field is not used; the price is recalculated
// from the supplied model parameters.
SwaptionModelSensitivities vasicek_swaption_model_sensitivities(
    double initial_rate,
    const SwaptionMarketQuote& quote,
    const VasicekParameters& parameters,
    const SwaptionSensitivityOptions& options = {});

SwaptionModelSensitivities cir_swaption_model_sensitivities(
    double initial_rate,
    const SwaptionMarketQuote& quote,
    const CIRParameters& parameters,
    const SwaptionSensitivityOptions& options = {});

} // namespace quant
