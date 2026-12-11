#include "quant/cir.hpp"
#include "quant/vasicek.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct MonteCarloStatistics
{
    double mean;
    double standard_error;
};

template <typename PathSimulator>
MonteCarloStatistics estimate_discount_factor(
    std::size_t simulations,
    std::size_t steps,
    double maturity,
    std::uint64_t seed,
    PathSimulator simulate_path)
{
    if (simulations < 2)
        throw std::invalid_argument("At least two simulations are required.");

    double mean = 0.0;
    double sum_squared_deviations = 0.0;

    for (std::size_t i = 0; i < simulations; ++i)
    {
        const auto path = simulate_path(
            maturity, steps, seed + static_cast<std::uint64_t>(i));

        const double dt = maturity / static_cast<double>(steps);

        double integrated_rate =
            0.5 * path.front().short_rate
            + 0.5 * path.back().short_rate;

        for (std::size_t j = 1; j + 1 < path.size(); ++j)
            integrated_rate += path[j].short_rate;

        integrated_rate *= dt;

        const double discount_factor = std::exp(-integrated_rate);

        const double delta = discount_factor - mean;
        mean += delta / static_cast<double>(i + 1);

        const double updated_delta = discount_factor - mean;
        sum_squared_deviations += delta * updated_delta;
    }

    const double sample_variance =
        sum_squared_deviations / static_cast<double>(simulations - 1);

    return {
        mean,
        std::sqrt(sample_variance / static_cast<double>(simulations))
    };
}

template <typename PathSimulator>
void run_model(
    const std::string& model_name,
    double analytical_price,
    double maturity,
    PathSimulator simulate_path)
{
    constexpr std::uint64_t seed = 20261211;
    constexpr std::size_t fixed_steps = 96;
    constexpr std::size_t fixed_simulations = 2500;

    std::cout << model_name << '\n';
    std::cout << std::string(model_name.size(), '-') << '\n';
    std::cout << "Analytical ZCB price: " << analytical_price << "\n\n";

    std::cout << "Sampling convergence (fixed time steps = "
              << fixed_steps << ")\n";
    std::cout << "Paths       Estimate       Std. error     Difference\n";

    for (const std::size_t simulations : {2500U, 5000U, 10000U})
    {
        const auto result = estimate_discount_factor(
            simulations, fixed_steps, maturity, seed, simulate_path);

        std::cout << std::setw(6) << simulations
                  << "    " << std::setw(12) << result.mean
                  << "    " << std::setw(12) << result.standard_error
                  << "    " << std::setw(12)
                  << result.mean - analytical_price << '\n';
    }

    std::cout << "\nTime-grid convergence (fixed paths = "
              << fixed_simulations << ")\n";
    std::cout << "Steps       Estimate       Std. error     Difference\n";

    for (const std::size_t steps : {24U, 48U, 96U, 192U})
    {
        const auto result = estimate_discount_factor(
            fixed_simulations, steps, maturity, seed, simulate_path);

        std::cout << std::setw(5) << steps
                  << "    " << std::setw(12) << result.mean
                  << "    " << std::setw(12) << result.standard_error
                  << "    " << std::setw(12)
                  << result.mean - analytical_price << '\n';
    }

    std::cout << '\n';
}

} // namespace

int main()
{
    using namespace quant;

    constexpr double initial_rate = 0.04;
    constexpr double maturity = 5.0;

    const VasicekParameters vasicek_parameters{
        0.6, 0.05, 0.015
    };

    const CIRParameters cir_parameters{
        0.7, 0.05, 0.08
    };

    const double vasicek_price = vasicek_zero_coupon_bond_price(
        initial_rate, maturity, vasicek_parameters);

    const double cir_price = cir_zero_coupon_bond_price(
        initial_rate, maturity, cir_parameters);

    const auto vasicek_simulator =
        [=](double T, std::size_t steps, std::uint64_t seed)
        {
            return simulate_vasicek_path(
                initial_rate, T, steps, vasicek_parameters, seed);
        };

    const auto cir_simulator =
        [=](double T, std::size_t steps, std::uint64_t seed)
        {
            return simulate_cir_path(
                initial_rate, T, steps, cir_parameters, seed);
        };

    std::cout << std::fixed << std::setprecision(8);
    std::cout << "Zero-Coupon Bond Monte Carlo Validation\n";
    std::cout << "========================================\n";
    std::cout << "Initial short rate: " << initial_rate << '\n';
    std::cout << "Maturity:           " << maturity << " years\n";
    std::cout << "Integration:        trapezoidal rule\n";
    std::cout << "Path transitions:   exact model transitions\n\n";

    run_model(
        "Vasicek model", vasicek_price, maturity, vasicek_simulator);

    run_model(
        "CIR model", cir_price, maturity, cir_simulator);

    return 0;
}
