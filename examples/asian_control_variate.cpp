#include "quant/asian.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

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
    double price;
    double standard_error;
    double beta;
    double variance_reduction;
    double elapsed_ms;
};

ExperimentResult run_experiment(
    quant::OptionType option_type,
    const std::string& option_name,
    const std::string& method_name,
    std::uint64_t simulations,
    bool antithetic,
    bool control_variate,
    double baseline_variance)
{
    const auto start = std::chrono::steady_clock::now();

    quant::AsianOptionResult result;

    if (control_variate)
    {
        result = quant::asian_option_price_control_variate(
            SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
            MONITORING_STEPS, simulations, option_type,
            SEED, antithetic);
    }
    else
    {
        result = quant::asian_option_price(
            SPOT, STRIKE, RATE, VOLATILITY, MATURITY,
            MONITORING_STEPS, simulations, option_type,
            SEED, antithetic);
    }

    const auto end = std::chrono::steady_clock::now();

    const double elapsed_ms =
        std::chrono::duration<double, std::milli>(
            end - start).count();

    const double variance =
        result.standard_error * result.standard_error;

    const double variance_reduction =
        method_name == "Standard"
            ? 0.0
            : 100.0 * (1.0 - variance / baseline_variance);

    return {
        option_name,
        method_name,
        simulations,
        result.price,
        result.standard_error,
        result.control_variate_coefficient,
        variance_reduction,
        elapsed_ms
    };
}

void print_result(const ExperimentResult& result)
{
    std::cout
        << std::setw(5) << result.option
        << std::setw(23) << result.method
        << std::setw(10) << result.simulations
        << std::setw(13) << result.price
        << std::setw(12) << result.standard_error
        << std::setw(10) << result.beta
        << std::setw(12) << result.variance_reduction
        << std::setw(12) << result.elapsed_ms
        << '\n';
}

} // namespace

int main()
{
    constexpr std::array<std::uint64_t, 5> SIMULATION_COUNTS = {
        1000, 5000, 10000, 50000, 100000
    };

    const std::vector<std::string> methods = {
        "Standard",
        "Antithetic",
        "Control variate",
        "Anti + control"
    };

    std::ofstream csv("asian_control_variate.csv");

    if (!csv)
    {
        std::cerr << "Could not open asian_control_variate.csv\n";
        return 1;
    }

    csv << "option,method,simulations,price,standard_error,"
           "beta,variance_reduction,elapsed_ms\n";

    std::cout << std::fixed << std::setprecision(6);

    std::cout << "Asian Option Control Variate Comparison\n";
    std::cout << "=======================================\n\n";

    std::cout << "Spot:              " << SPOT << '\n';
    std::cout << "Strike:            " << STRIKE << '\n';
    std::cout << "Interest rate:     " << RATE << '\n';
    std::cout << "Volatility:        " << VOLATILITY << '\n';
    std::cout << "Maturity:          " << MATURITY << '\n';
    std::cout << "Monitoring dates:  " << MONITORING_STEPS << "\n\n";

    std::cout
        << std::setw(5) << "Type"
        << std::setw(23) << "Method"
        << std::setw(10) << "Paths"
        << std::setw(13) << "Price"
        << std::setw(12) << "Std Error"
        << std::setw(10) << "Beta"
        << std::setw(12) << "Var Red %"
        << std::setw(12) << "Time (ms)"
        << '\n';

    std::cout << std::string(97, '-') << '\n';

    for (const auto& option : {
        std::pair{quant::OptionType::Call, std::string("CALL")},
        std::pair{quant::OptionType::Put, std::string("PUT")}
    })
    {
        for (const auto simulations : SIMULATION_COUNTS)
        {
            // Standard MC establishes the baseline variance.
            const auto baseline = run_experiment(
                option.first, option.second,
                "Standard", simulations,
                false, false, 1.0);

            const double baseline_variance =
                baseline.standard_error * baseline.standard_error;

            print_result(baseline);

            csv << baseline.option << ','
                << baseline.method << ','
                << baseline.simulations << ','
                << baseline.price << ','
                << baseline.standard_error << ','
                << baseline.beta << ','
                << baseline.variance_reduction << ','
                << baseline.elapsed_ms << '\n';

            const std::array<std::pair<bool, bool>, 3> configurations = {{
                {true, false},
                {false, true},
                {true, true}
            }};

            const std::array<std::string, 3> names = {
                "Antithetic",
                "Control variate",
                "Anti + control"
            };

            for (std::size_t i = 0; i < configurations.size(); ++i)
            {
                const auto [antithetic, control_variate] =
                    configurations[i];

                const auto result = run_experiment(
                    option.first,
                    option.second,
                    names[i],
                    simulations,
                    antithetic,
                    control_variate,
                    baseline_variance);

                print_result(result);

                csv << result.option << ','
                    << result.method << ','
                    << result.simulations << ','
                    << result.price << ','
                    << result.standard_error << ','
                    << result.beta << ','
                    << result.variance_reduction << ','
                    << result.elapsed_ms << '\n';
            }

            std::cout << '\n';
        }
    }

    std::cout << "Results written to asian_control_variate.csv\n";

    return 0;
}