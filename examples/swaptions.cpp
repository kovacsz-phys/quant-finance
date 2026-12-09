#include "quant/interest_rate_derivatives.hpp"

#include <iomanip>
#include <iostream>
#include <vector>

int main()
{
    using namespace quant;

    constexpr double initial_rate = 0.04;
    constexpr double expiry = 1.0;
    constexpr double fixed_rate = 0.04;
    constexpr double notional = 1'000'000.0;

    const std::vector<double> payment_times{
        2.0, 3.0, 4.0, 5.0
    };

    constexpr std::size_t steps = 252;
    constexpr std::uint64_t simulations = 100'000;
    constexpr std::uint64_t seed = 42;

    const VasicekParameters vasicek{
        0.6, 0.05, 0.015
    };

    const CIRParameters cir{
        0.7, 0.05, 0.08
    };

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "European Swaption Pricing\n";
    std::cout << "=========================\n\n";

    std::cout << "Contract parameters\n";
    std::cout << "Initial rate: " << initial_rate << '\n';
    std::cout << "Expiry:       " << expiry << " years\n";
    std::cout << "Fixed rate:   " << fixed_rate << '\n';
    std::cout << "Notional:     " << notional << '\n';
    std::cout << "Payment dates:";

    for (double date : payment_times)
        std::cout << ' ' << date;

    std::cout << " years\n";
    std::cout << "Simulations:  " << simulations << "\n\n";

    auto print_result = [](const char* name,
                           const MonteCarloResult& result)
    {
        std::cout << name << '\n';
        std::cout << "  Price: " << result.price << '\n';
        std::cout << "  Standard error: "
                  << result.standard_error << '\n';
        std::cout << "  95% confidence interval: ["
                  << result.confidence_interval_lower << ", "
                  << result.confidence_interval_upper << "]\n\n";
    };

    std::cout << "Vasicek model\n";
    std::cout << "-------------\n";

    print_result("Payer swaption",
        vasicek_payer_swaption_price_mc(
            initial_rate, expiry, payment_times,
            fixed_rate, notional, steps, simulations,
            vasicek, seed));

    print_result("Receiver swaption",
        vasicek_receiver_swaption_price_mc(
            initial_rate, expiry, payment_times,
            fixed_rate, notional, steps, simulations,
            vasicek, seed));

    std::cout << "CIR model\n";
    std::cout << "---------\n";

    print_result("Payer swaption",
        cir_payer_swaption_price_mc(
            initial_rate, expiry, payment_times,
            fixed_rate, notional, steps, simulations,
            cir, seed));

    print_result("Receiver swaption",
        cir_receiver_swaption_price_mc(
            initial_rate, expiry, payment_times,
            fixed_rate, notional, steps, simulations,
            cir, seed));

    return 0;
}
