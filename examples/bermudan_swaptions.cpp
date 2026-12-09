#include "quant/interest_rate_derivatives.hpp"

#include <iomanip>
#include <iostream>
#include <vector>

int main()
{
    using namespace quant;

    const double initial_rate = 0.04;
    const double fixed_rate = 0.04;
    const double notional = 1000000.0;

    const std::vector<double> exercise_times{0.5, 1.0, 1.5};
    const std::vector<double> payment_times{2.0, 3.0, 4.0, 5.0};

    const std::size_t steps = 200;
    const std::uint64_t simulations = 20000;

    const VasicekParameters vasicek{0.6, 0.05, 0.015};
    const CIRParameters cir{0.7, 0.05, 0.08};

    const auto print = [](const char* name,
                          const MonteCarloResult& result)
    {
        std::cout << std::left << std::setw(34) << name
                  << " Price: " << std::setw(12) << result.price
                  << " Std. error: " << result.standard_error
                  << '\n';
    };

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "Bermudan Swaption Pricing\n";
    std::cout << "=========================\n\n";

    std::cout << "Exercise dates: ";
    for (double t : exercise_times)
        std::cout << t << " ";
    std::cout << "\nPayment dates:  ";
    for (double t : payment_times)
        std::cout << t << " ";
    std::cout << "\nSimulations:    " << simulations << "\n\n";

    print("Vasicek payer:",
        vasicek_bermudan_payer_swaption_price_mc(
            initial_rate, exercise_times, payment_times,
            fixed_rate, notional, steps, simulations, vasicek));

    print("Vasicek receiver:",
        vasicek_bermudan_receiver_swaption_price_mc(
            initial_rate, exercise_times, payment_times,
            fixed_rate, notional, steps, simulations, vasicek));

    print("CIR payer:",
        cir_bermudan_payer_swaption_price_mc(
            initial_rate, exercise_times, payment_times,
            fixed_rate, notional, steps, simulations, cir));

    print("CIR receiver:",
        cir_bermudan_receiver_swaption_price_mc(
            initial_rate, exercise_times, payment_times,
            fixed_rate, notional, steps, simulations, cir));

    return 0;
}
