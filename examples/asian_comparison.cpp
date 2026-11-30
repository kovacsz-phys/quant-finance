#include "quant/asian.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

namespace {

constexpr double SPOT = 100.0;
constexpr double STRIKE = 100.0;
constexpr double RATE = 0.05;
constexpr double VOLATILITY = 0.20;
constexpr double MATURITY = 1.0;

constexpr std::uint64_t MONITORING_STEPS = 252;
constexpr std::uint64_t SEED = 42;

struct ExperimentResult
{
    std::string option;
    std::string method;
    std::uint64_t simulations;
    double arithmetic_price;
    double standard_error;
    double confidence_lower;
    double confidence_upper;
    double geometric_price;
    double geometric_gap;
    double elapsed_ms;
};

ExperimentResult run_experiment(
    quant::OptionType option_type,
    const std::string& option_name,
    const std::string& method_name,
    std::uint64_t simulations,
    bool antithetic)
{
    const double geometric_price =
        quant::geometric_asian_option_price(
            SPOT,
            STRIKE,
            RATE,
            VOLATILITY,
            MATURITY,
            MONITORING_STEPS,
            option_type);

    const auto start = std::chrono::steady_clock::now();

    const auto result = quant::asian_option_price(
        SPOT,
        STRIKE,
        RATE,
        VOLATILITY,
        MATURITY,
        MONITORING_STEPS,
        simulations,
        option_type,
        SEED,
        antithetic);

    const auto end = std::chrono::steady_clock::now();

    const double elapsed_ms =
        std::chrono::duration<double, std::milli>(
            end - start).count();

    // Both gaps should be non-negative:
    // Call: arithmetic - geometric
    // Put:  geometric - arithmetic
    const double gap =
        option_type == quant::OptionType::Call
            ? result.price - geometric_price
            : geometric_price - result.price;

    return {
        option_name,
        method_name,
        simulations,
        result.price,
        result.standard_error,
        result.confidence_interval_lower,
        result.confidence_interval_upper,
        geometric_price,
        gap,
        elapsed_ms
    };
}

void print_result(const ExperimentResult& result)
{
    std::cout
        << std::setw(5) << result.option
        << std::setw(12) << result.method
        << std::setw(12) << result.simulations
        << std::setw(14) << result.arithmetic_price
        << std::setw(12) << result.standard_error
        << std::setw(14) << result.geometric_price
        << std::setw(12) << result.geometric_gap
        << std::setw(12) << result.elapsed_ms
        << '\n';
}

} // namespace

int main()
{
    constexpr std::array<std::uint64_t, 5> SIMULATION_COUNTS = {
        1000,
        5000,
        10000,
        50000,
        100000
    };

    std::ofstream csv("asian_comparison.csv");

    if (!csv)
    {
        std::cerr << "Could not open asian_comparison.csv\n";
        return 1;
    }

    csv << "option,method,simulations,arithmetic_price,"
           "standard_error,confidence_lower,confidence_upper,"
           "geometric_price,geometric_gap,elapsed_ms\n";

    std::cout << std::fixed << std::setprecision(6);

    std::cout << "Asian Option Monte Carlo Comparison\n";
    std::cout << "===================================\n\n";

    std::cout << "Spot:              " << SPOT << '\n';
    std::cout << "Strike:            " << STRIKE << '\n';
    std::cout << "Interest rate:     " << RATE << '\n';
    std::cout << "Volatility:        " << VOLATILITY << '\n';
    std::cout << "Maturity:          " << MATURITY << '\n';
    std::cout << "Monitoring dates:  " << MONITORING_STEPS << "\n\n";

    std::cout
        << std::setw(5) << "Type"
        << std::setw(12) << "Method"
        << std::setw(12) << "Paths"
        << std::setw(14) << "Arithmetic"
        << std::setw(12) << "Std Error"
        << std::setw(14) << "Geometric"
        << std::setw(12) << "Gap"
        << std::setw(12) << "Time (ms)"
        << '\n';

    std::cout << std::string(93, '-') << '\n';

    for (const auto& option : {
             std::pair{quant::OptionType::Call, std::string("CALL")},
             std::pair{quant::OptionType::Put, std::string("PUT")}})
    {
        for (const auto simulations : SIMULATION_COUNTS)
        {
            for (const bool antithetic : {false, true})
            {
                const std::string method =
                    antithetic ? "Antithetic" : "Standard";

                const auto result = run_experiment(
                    option.first,
                    option.second,
                    method,
                    simulations,
                    antithetic);

                print_result(result);

                csv << result.option << ','
                    << result.method << ','
                    << result.simulations << ','
                    << result.arithmetic_price << ','
                    << result.standard_error << ','
                    << result.confidence_lower << ','
                    << result.confidence_upper << ','
                    << result.geometric_price << ','
                    << result.geometric_gap << ','
                    << result.elapsed_ms << '\n';
            }
        }

        std::cout << '\n';
    }

    std::cout << "Results written to asian_comparison.csv\n";

    return 0;
}