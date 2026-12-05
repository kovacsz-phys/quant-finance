#include "quant/sabr_calibration.hpp"

#include <iomanip>
#include <iostream>
#include <vector>

int main()
{
    // Synthetic market parameters.
    const quant::SABRParameters true_parameters{
        0.25, 0.70, -0.35, 0.55
    };

    const double forward = 100.0;
    const double maturity = 1.0;

    const std::vector<double> strikes{
        70.0, 80.0, 90.0, 95.0, 100.0,
        105.0, 110.0, 120.0, 130.0
    };

    // Generate synthetic market implied volatilities.
    std::vector<double> market_volatilities;

    for (double strike : strikes)
    {
        market_volatilities.push_back(
            quant::sabr_lognormal_implied_volatility(
                forward,
                strike,
                maturity,
                true_parameters));
    }

    // Initial calibration guess.
    const quant::SABRParameters initial_guess{
        0.22, 0.70, -0.20, 0.40
    };

    // Calibrate alpha, rho and nu while keeping beta fixed.
    const auto result = quant::calibrate_sabr_lognormal(
        forward,
        strikes,
        market_volatilities,
        maturity,
        initial_guess,
        10000,
        1e-8);

    const auto& calibrated = result.parameters;

    std::cout << std::fixed << std::setprecision(8);

    std::cout << "SABR Calibration Example\n";
    std::cout << "========================\n\n";

    std::cout << "Market conditions\n";
    std::cout << "-----------------\n";
    std::cout << "Forward:  " << forward << '\n';
    std::cout << "Maturity: " << maturity << " years\n\n";

    std::cout << "SABR parameters\n";
    std::cout << "---------------\n";

    std::cout << std::setw(12) << "Parameter"
              << std::setw(16) << "True"
              << std::setw(16) << "Initial"
              << std::setw(16) << "Calibrated"
              << '\n';

    std::cout << std::string(60, '-') << '\n';

    std::cout << std::setw(12) << "alpha"
              << std::setw(16) << true_parameters.alpha
              << std::setw(16) << initial_guess.alpha
              << std::setw(16) << calibrated.alpha
              << '\n';

    std::cout << std::setw(12) << "beta"
              << std::setw(16) << true_parameters.beta
              << std::setw(16) << initial_guess.beta
              << std::setw(16) << calibrated.beta
              << '\n';

    std::cout << std::setw(12) << "rho"
              << std::setw(16) << true_parameters.rho
              << std::setw(16) << initial_guess.rho
              << std::setw(16) << calibrated.rho
              << '\n';

    std::cout << std::setw(12) << "nu"
              << std::setw(16) << true_parameters.nu
              << std::setw(16) << initial_guess.nu
              << std::setw(16) << calibrated.nu
              << "\n\n";

    std::cout << "Calibration diagnostics\n";
    std::cout << "-----------------------\n";
    std::cout << "Converged: "
              << std::boolalpha << result.converged << '\n';
    std::cout << "Iterations: "
              << result.iterations << '\n';
    std::cout << "RMSE: "
              << result.root_mean_squared_error << '\n';

    std::cout << "\nImplied volatility smile\n";
    std::cout << "------------------------\n";

    std::cout << std::setw(12) << "Strike"
              << std::setw(20) << "Market volatility"
              << std::setw(20) << "Calibrated volatility"
              << std::setw(16) << "Absolute error"
              << '\n';

    std::cout << std::string(68, '-') << '\n';

    for (std::size_t i = 0; i < strikes.size(); ++i)
    {
        const double fitted_volatility =
            quant::sabr_lognormal_implied_volatility(
                forward,
                strikes[i],
                maturity,
                calibrated);

        const double error =
            std::abs(fitted_volatility - market_volatilities[i]);

        std::cout << std::setw(12) << strikes[i]
                  << std::setw(20) << market_volatilities[i]
                  << std::setw(20) << fitted_volatility
                  << std::setw(16) << error
                  << '\n';
    }

    return result.converged ? 0 : 1;
}
