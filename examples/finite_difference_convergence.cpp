#include "quant/finite_difference.hpp"
#include "quant/black_scholes.hpp"

#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

int main()
{
    constexpr double spot = 100.0;
    constexpr double strike = 100.0;
    constexpr double rate = 0.05;
    constexpr double volatility = 0.20;
    constexpr double maturity = 1.0;

    const std::array<std::size_t, 4> spot_step_counts = {
        50, 100, 200, 400
    };

    struct SchemeInfo
    {
        quant::FiniteDifferenceScheme scheme;
        const char* name;
    };

    const std::array<SchemeInfo, 3> schemes = {{
        {quant::FiniteDifferenceScheme::ExplicitEuler, "ExplicitEuler"},
        {quant::FiniteDifferenceScheme::ImplicitEuler, "ImplicitEuler"},
        {quant::FiniteDifferenceScheme::CrankNicolson, "CrankNicolson"}
    }};

    const double reference_call = quant::black_scholes_call(
        spot, strike, rate, volatility, maturity);

    const double reference_put = quant::black_scholes_put(
        spot, strike, rate, volatility, maturity);

    std::ofstream csv("finite_difference_convergence.csv");

    if (!csv)
    {
        std::cerr << "Error: Could not create CSV file.\n";
        return 1;
    }

    csv << "scheme,log_price_steps,time_steps,call_price,call_error,"
           "put_price,put_error\n";

    std::cout << std::fixed << std::setprecision(8);

    std::cout << "Black-Scholes reference prices\n";
    std::cout << "Call: " << reference_call << '\n';
    std::cout << "Put:  " << reference_put << "\n\n";

    std::cout
        << std::setw(18) << "Scheme"
        << std::setw(10) << "Grid"
        << std::setw(16) << "Call Price"
        << std::setw(16) << "Call Error"
        << std::setw(16) << "Put Price"
        << std::setw(16) << "Put Error"
        << '\n';

    std::cout << std::string(92, '-') << '\n';

    for (const auto& scheme : schemes)
    {
        for (const std::size_t log_price_steps : spot_step_counts)
        {
            const std::size_t time_steps = log_price_steps * log_price_steps / 20;

            const auto call = quant::finite_difference_price(
                spot, strike, rate, volatility, maturity,
                quant::OptionType::Call,
                scheme.scheme,
                log_price_steps, time_steps);

            const auto put = quant::finite_difference_price(
                spot, strike, rate, volatility, maturity,
                quant::OptionType::Put,
                scheme.scheme,
                log_price_steps, time_steps);

            const double call_error =
                std::abs(call.price - reference_call);

            const double put_error =
                std::abs(put.price - reference_put);

            csv << scheme.name << ','
                << log_price_steps << ','
                << time_steps << ','
                << call.price << ','
                << call_error << ','
                << put.price << ','
                << put_error << '\n';

            std::cout
                << std::setw(18) << scheme.name
                << std::setw(10) << log_price_steps
                << std::setw(16) << call.price
                << std::setw(16) << call_error
                << std::setw(16) << put.price
                << std::setw(16) << put_error
                << '\n';
        }

        std::cout << '\n';
    }

    std::cout << "Results written to finite_difference_convergence.csv\n";

    return 0;
}
