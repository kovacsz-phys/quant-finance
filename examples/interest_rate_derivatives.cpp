#include "quant/interest_rate_derivatives.hpp"

#include <iomanip>
#include <iostream>

int main()
{
    using namespace quant;

    constexpr double initial_rate = 0.04;
    constexpr double reset_time = 1.0;
    constexpr double payment_time = 1.25;
    constexpr double strike = 0.04;
    constexpr double notional = 1'000'000.0;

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
    std::cout << "Interest Rate Derivatives\n";
    std::cout << "=========================\n\n";

    std::cout << "Contract parameters\n";
    std::cout << "Initial rate: " << initial_rate << '\n';
    std::cout << "Reset time:   " << reset_time << " years\n";
    std::cout << "Payment time: " << payment_time << " years\n";
    std::cout << "Strike:       " << strike << '\n';
    std::cout << "Notional:     " << notional << '\n';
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

    print_result("Caplet",
        vasicek_caplet_price_mc(
            initial_rate, reset_time, payment_time,
            strike, notional, steps, simulations,
            vasicek, seed));

    print_result("Floorlet",
        vasicek_floorlet_price_mc(
            initial_rate, reset_time, payment_time,
            strike, notional, steps, simulations,
            vasicek, seed));

    std::cout << "CIR model\n";
    std::cout << "---------\n";

    print_result("Caplet",
        cir_caplet_price_mc(
            initial_rate, reset_time, payment_time,
            strike, notional, steps, simulations,
            cir, seed));

    print_result("Floorlet",
        cir_floorlet_price_mc(
            initial_rate, reset_time, payment_time,
            strike, notional, steps, simulations,
            cir, seed));

    return 0;
}