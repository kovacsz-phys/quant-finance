#include "quant/finite_difference.hpp"
#include "quant/binomial.hpp"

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

    constexpr std::size_t binomial_steps = 2000;

    const std::array<std::size_t, 4> grid_sizes = {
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

    const double reference_call = quant::crr_binomial_price(
        spot, strike, rate, volatility, maturity,
        binomial_steps,
        quant::OptionType::Call,
        quant::ExerciseStyle::American);

    const double reference_put = quant::crr_binomial_price(
        spot, strike, rate, volatility, maturity,
        binomial_steps,
        quant::OptionType::Put,
        quant::ExerciseStyle::American);

    std::ofstream csv("american_finite_difference.csv");

    if (!csv)
    {
        std::cerr << "Error: Could not create CSV file.\n";
        return 1;
    }

    csv << "scheme,log_price_steps,time_steps,"
           "call_price,call_error,put_price,put_error\n";

    std::cout << std::fixed << std::setprecision(8);

    std::cout << "American CRR reference prices ("
              << binomial_steps << " steps)\n";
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
        for (const std::size_t steps : grid_sizes)
        {
            const std::size_t time_steps = steps * steps / 20;

            const auto call = quant::finite_difference_price(
                spot, strike, rate, volatility, maturity,
                quant::OptionType::Call,
                scheme.scheme,
                steps, time_steps,
                quant::ExerciseStyle::American);

            const auto put = quant::finite_difference_price(
                spot, strike, rate, volatility, maturity,
                quant::OptionType::Put,
                scheme.scheme,
                steps, time_steps,
                quant::ExerciseStyle::American);

            const double call_error =
                std::abs(call.price - reference_call);

            const double put_error =
                std::abs(put.price - reference_put);

            csv << scheme.name << ','
                << steps << ','
                << time_steps << ','
                << call.price << ','
                << call_error << ','
                << put.price << ','
                << put_error << '\n';

            std::cout
                << std::setw(18) << scheme.name
                << std::setw(10) << steps
                << std::setw(16) << call.price
                << std::setw(16) << call_error
                << std::setw(16) << put.price
                << std::setw(16) << put_error
                << '\n';
        }

        std::cout << '\n';
    }

    std::cout
        << "Results written to american_finite_difference.csv\n";

    return 0;
}