#include "quant/heston_analytical.hpp"
#include "quant/heston_monte_carlo.hpp"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

int main()
{
    constexpr double spot = 100.0;
    constexpr double strike = 100.0;
    constexpr double rate = 0.05;
    constexpr double dividend_yield = 0.02;
    constexpr double maturity = 1.0;

    constexpr std::uint64_t simulations = 200000;
    constexpr std::uint64_t seed = 42;

    const quant::HestonParameters parameters{
        0.04,   // Initial variance
        2.0,    // Mean-reversion rate
        0.04,   // Long-run variance
        0.30,   // Volatility of variance
        -0.70   // Correlation
    };

    const std::vector<std::size_t> step_counts{
        12, 24, 48, 96, 192, 384, 768
    };

    // Analytical Heston reference prices.
    const double analytical_call = quant::heston_european_call(
        spot, strike, rate, dividend_yield,
        maturity, parameters
    );

    const double analytical_put = quant::heston_european_put(
        spot, strike, rate, dividend_yield,
        maturity, parameters
    );

    std::ofstream csv("heston_convergence.csv");

    if (!csv)
    {
        std::cerr << "Could not open CSV output file.\n";
        return 1;
    }

    csv << "steps,"
        << "call_price,call_se,call_error,"
        << "call_ci_lower,call_ci_upper,"
        << "put_price,put_se,put_error,"
        << "put_ci_lower,put_ci_upper,"
        << "elapsed_ms\n";

    std::cout << std::fixed << std::setprecision(6);

    std::cout << "Heston Monte Carlo time-step convergence\n\n";

    std::cout << "Simulations: " << simulations << '\n';
    std::cout << "Seed:        " << seed << '\n';
    std::cout << "Antithetic variates: enabled\n\n";

    std::cout << "Analytical reference prices:\n";
    std::cout << "Call: " << analytical_call << '\n';
    std::cout << "Put:  " << analytical_put << "\n\n";

    std::cout
        << std::setw(8)  << "Steps"
        << std::setw(12) << "Call"
        << std::setw(12) << "Call SE"
        << std::setw(12) << "Call Err"
        << std::setw(12) << "Put"
        << std::setw(12) << "Put SE"
        << std::setw(12) << "Put Err"
        << std::setw(12) << "Time(ms)"
        << '\n';

    std::cout << std::string(92, '-') << '\n';

    for (const auto steps : step_counts)
    {
        const auto start = std::chrono::steady_clock::now();

        const auto call = quant::heston_monte_carlo_price(
            spot,
            strike,
            rate,
            dividend_yield,
            maturity,
            simulations,
            steps,
            quant::OptionType::Call,
            parameters,
            seed,
            true
        );

        const auto put = quant::heston_monte_carlo_price(
            spot,
            strike,
            rate,
            dividend_yield,
            maturity,
            simulations,
            steps,
            quant::OptionType::Put,
            parameters,
            seed,
            true
        );

        const auto end = std::chrono::steady_clock::now();

        const double elapsed_ms =
            std::chrono::duration<double, std::milli>(
                end - start
            ).count();

        const double call_error =
            std::abs(call.price - analytical_call);

        const double put_error =
            std::abs(put.price - analytical_put);

        std::cout
            << std::setw(8)  << steps
            << std::setw(12) << call.price
            << std::setw(12) << call.standard_error
            << std::setw(12) << call_error
            << std::setw(12) << put.price
            << std::setw(12) << put.standard_error
            << std::setw(12) << put_error
            << std::setw(12) << elapsed_ms
            << '\n';

        csv << std::setprecision(12)
            << steps << ','
            << call.price << ','
            << call.standard_error << ','
            << call_error << ','
            << call.confidence_interval_lower << ','
            << call.confidence_interval_upper << ','
            << put.price << ','
            << put.standard_error << ','
            << put_error << ','
            << put.confidence_interval_lower << ','
            << put.confidence_interval_upper << ','
            << elapsed_ms << '\n';
    }

    csv.close();

    std::cout << "\nResults saved to heston_convergence.csv\n";

    return 0;
}
