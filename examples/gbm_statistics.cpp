#include "quant/gbm.hpp"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <stdexcept>

int main()
{
    constexpr double SPOT = 100.0;
    constexpr double RATE = 0.05;
    constexpr double VOLATILITY = 0.20;
    constexpr double MATURITY = 1.0;

    constexpr std::size_t STEPS = 252;
    constexpr std::uint64_t PATHS = 50000;
    constexpr std::uint64_t BASE_SEED = 42;

    // Theoretical GBM terminal-price statistics.
    const double theoretical_mean =
        SPOT * std::exp(RATE * MATURITY);

    const double theoretical_variance =
        SPOT * SPOT *
        std::exp(2.0 * RATE * MATURITY) *
        (std::exp(
            VOLATILITY * VOLATILITY * MATURITY) - 1.0);

    // Welford's online algorithm.
    double mean = 0.0;
    double m2 = 0.0;

    std::cout << "GBM Statistical Validation\n";
    std::cout << "==========================\n\n";

    std::cout << "Initial price:    " << SPOT << '\n';
    std::cout << "Interest rate:    " << RATE << '\n';
    std::cout << "Volatility:       " << VOLATILITY << '\n';
    std::cout << "Maturity:         " << MATURITY << '\n';
    std::cout << "Time steps:       " << STEPS << '\n';
    std::cout << "Simulated paths:  " << PATHS << "\n\n";

    const auto start = std::chrono::steady_clock::now();

    for (std::uint64_t i = 0; i < PATHS; ++i)
    {
        const auto path = quant::simulate_gbm_path(
            SPOT,
            RATE,
            VOLATILITY,
            MATURITY,
            STEPS,
            BASE_SEED + i
        );

        const double terminal_price = path.back();

        const double delta = terminal_price - mean;

        mean += delta / static_cast<double>(i + 1);

        const double delta2 = terminal_price - mean;

        m2 += delta * delta2;
    }

    const auto end = std::chrono::steady_clock::now();

    const double elapsed_ms =
        std::chrono::duration<double, std::milli>(
            end - start).count();

    const double empirical_variance =
        m2 / static_cast<double>(PATHS - 1);

    const double mean_error =
        std::abs(mean - theoretical_mean) /
        theoretical_mean * 100.0;

    const double variance_error =
        std::abs(empirical_variance - theoretical_variance) /
        theoretical_variance * 100.0;

    std::cout << std::fixed << std::setprecision(6);

    std::cout << "Terminal Price Statistics\n";
    std::cout << "-------------------------\n";

    std::cout << std::setw(25) << "Theoretical mean: "
              << theoretical_mean << '\n';

    std::cout << std::setw(25) << "Empirical mean: "
              << mean << '\n';

    std::cout << std::setw(25) << "Mean relative error: "
              << mean_error << "%\n\n";

    std::cout << std::setw(25) << "Theoretical variance: "
              << theoretical_variance << '\n';

    std::cout << std::setw(25) << "Empirical variance: "
              << empirical_variance << '\n';

    std::cout << std::setw(25) << "Variance relative error: "
              << variance_error << "%\n\n";

    std::cout << "Performance\n";
    std::cout << "-----------\n";

    std::cout << "Elapsed time: "
              << elapsed_ms << " ms\n";

    std::cout << "Paths per second: "
              << PATHS / (elapsed_ms / 1000.0)
              << '\n';

    return 0;
}