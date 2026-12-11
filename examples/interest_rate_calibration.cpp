#include "quant/interest_rate_calibration.hpp"

#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>

int main()
{
    using namespace quant;

    constexpr double initial_rate = 0.04;

    const std::vector<double> maturities{
        0.5, 1.0, 2.0, 3.0, 5.0, 7.0, 10.0, 15.0
    };

    std::cout << std::fixed << std::setprecision(8);
    std::cout << "Interest Rate Model Calibration\n";
    std::cout << "================================\n\n";
    std::cout << "Illustrative calibration using synthetic yield curves.\n";
    std::cout << "Initial short rate: " << initial_rate << "\n\n";

    // ---------------------------------------------------------
    // Vasicek calibration
    // ---------------------------------------------------------

    const VasicekParameters vasicek_true{
        0.6, 0.08, 0.03
    };

    ZeroCouponYieldCurve vasicek_market_curve;
    vasicek_market_curve.maturities = maturities;

    for (double maturity : maturities)
    {
        const double price = vasicek_zero_coupon_bond_price(
            initial_rate, maturity, vasicek_true);

        vasicek_market_curve.continuously_compounded_yields.push_back(
            -std::log(price) / maturity);
    }

    const VasicekParameters vasicek_initial_guess{
        0.8, 0.06, 0.02
    };

    const VasicekCalibrationBounds vasicek_bounds{
        0.1, 1.5,
        0.02, 0.15,
        0.005, 0.08
    };

    const auto vasicek_result = calibrate_vasicek(
        initial_rate,
        vasicek_market_curve,
        vasicek_initial_guess,
        vasicek_bounds);

    std::cout << "Vasicek Model\n";
    std::cout << "-------------\n";
    std::cout << "Synthetic parameters:\n";
    std::cout << "  Mean reversion: " << vasicek_true.mean_reversion_rate << '\n';
    std::cout << "  Long-run rate:  " << vasicek_true.long_run_rate << '\n';
    std::cout << "  Volatility:     " << vasicek_true.volatility << '\n';

    std::cout << "Calibrated parameters:\n";
    std::cout << "  Mean reversion: "
              << vasicek_result.parameters.mean_reversion_rate << '\n';
    std::cout << "  Long-run rate:  "
              << vasicek_result.parameters.long_run_rate << '\n';
    std::cout << "  Volatility:     "
              << vasicek_result.parameters.volatility << '\n';
    std::cout << "  Yield RMSE:     "
              << vasicek_result.root_mean_squared_error << '\n';
    std::cout << "  Iterations:     " << vasicek_result.iterations << '\n';
    std::cout << "  Converged:      "
              << (vasicek_result.converged ? "yes" : "no") << "\n\n";

    // ---------------------------------------------------------
    // CIR calibration
    // ---------------------------------------------------------

    const CIRParameters cir_true{
        1.5, 0.05, 0.12
    };

    ZeroCouponYieldCurve cir_market_curve;
    cir_market_curve.maturities = maturities;

    for (double maturity : maturities)
    {
        const double price = cir_zero_coupon_bond_price(
            initial_rate, maturity, cir_true);

        cir_market_curve.continuously_compounded_yields.push_back(
            -std::log(price) / maturity);
    }

    const CIRParameters cir_initial_guess{
        1.0, 0.07, 0.08
    };

    const CIRCalibrationBounds cir_bounds{
        0.3, 3.0,
        0.02, 0.10,
        0.03, 0.25
    };

    const auto cir_result = calibrate_cir(
        initial_rate,
        cir_market_curve,
        cir_initial_guess,
        cir_bounds);

    std::cout << "CIR Model\n";
    std::cout << "---------\n";
    std::cout << "Synthetic parameters:\n";
    std::cout << "  Mean reversion: " << cir_true.mean_reversion_rate << '\n';
    std::cout << "  Long-run rate:  " << cir_true.long_run_rate << '\n';
    std::cout << "  Volatility:     " << cir_true.volatility << '\n';

    std::cout << "Calibrated parameters:\n";
    std::cout << "  Mean reversion: "
              << cir_result.parameters.mean_reversion_rate << '\n';
    std::cout << "  Long-run rate:  "
              << cir_result.parameters.long_run_rate << '\n';
    std::cout << "  Volatility:     "
              << cir_result.parameters.volatility << '\n';
    std::cout << "  Yield RMSE:     "
              << cir_result.root_mean_squared_error << '\n';
    std::cout << "  Iterations:     " << cir_result.iterations << '\n';
    std::cout << "  Converged:      "
              << (cir_result.converged ? "yes" : "no") << '\n';

    return 0;
}
