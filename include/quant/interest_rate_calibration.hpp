#pragma once

#include "quant/cir.hpp"
#include "quant/vasicek.hpp"

#include <cstddef>
#include <vector>

namespace quant {

// Market zero-coupon yields, expressed as continuously compounded
// annualized rates. Maturities are expressed in years.
struct ZeroCouponYieldCurve
{
    std::vector<double> maturities;
    std::vector<double> continuously_compounded_yields;
};

// Shared numerical optimizer settings.
struct InterestRateCalibrationOptions
{
    std::size_t max_iterations = 10000;
    double tolerance = 1e-8;
};

// Explicit parameter bounds for Vasicek calibration.
struct VasicekCalibrationBounds
{
    double min_mean_reversion_rate;
    double max_mean_reversion_rate;

    double min_long_run_rate;
    double max_long_run_rate;

    double min_volatility;
    double max_volatility;
};

// Explicit parameter bounds for CIR calibration.
struct CIRCalibrationBounds
{
    double min_mean_reversion_rate;
    double max_mean_reversion_rate;

    double min_long_run_rate;
    double max_long_run_rate;

    double min_volatility;
    double max_volatility;
};

// Result returned by either calibration routine.
template <typename Parameters>
struct InterestRateCalibrationResult
{
    Parameters parameters;
    double root_mean_squared_error;
    std::size_t iterations;
    bool converged;
};

// Calibrate the Vasicek model to market zero-coupon yields.
InterestRateCalibrationResult<VasicekParameters>
calibrate_vasicek(
    double initial_rate,
    const ZeroCouponYieldCurve& market_curve,
    const VasicekParameters& initial_guess,
    const VasicekCalibrationBounds& bounds,
    const InterestRateCalibrationOptions& options = {}
);

// Calibrate the CIR model to market zero-coupon yields.
InterestRateCalibrationResult<CIRParameters>
calibrate_cir(
    double initial_rate,
    const ZeroCouponYieldCurve& market_curve,
    const CIRParameters& initial_guess,
    const CIRCalibrationBounds& bounds,
    const InterestRateCalibrationOptions& options = {}
);

} // namespace quant
