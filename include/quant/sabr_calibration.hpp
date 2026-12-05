#pragma once

#include "quant/sabr.hpp"

#include <cstddef>
#include <vector>

namespace quant {

struct SABRCalibrationResult
{
    SABRParameters parameters;
    double root_mean_squared_error;
    std::size_t iterations;
    bool converged;
};

// Calibrate lognormal SABR parameters alpha, rho and nu
// to market implied volatilities using bounded least squares.
//
// Beta is held fixed at initial_guess.beta.
// The objective is the root mean squared volatility error.
SABRCalibrationResult calibrate_sabr_lognormal(
    double forward,
    const std::vector<double>& strikes,
    const std::vector<double>& market_volatilities,
    double maturity,
    const SABRParameters& initial_guess,
    std::size_t max_iterations = 1000,
    double tolerance = 1e-10
);

} // namespace quant
