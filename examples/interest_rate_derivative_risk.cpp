#include "quant/interest_rate_derivative_risk.hpp"

#include <iomanip>
#include <iostream>

int main()
{
    constexpr double initial_rate = 0.04;

    const quant::SwaptionMarketQuote quote{
        1.0,
        {1.5, 2.0, 2.5, 3.0, 3.5},
        0.045,
        1'000'000.0,
        quant::SwaptionType::Payer,
        0.0
    };

    const quant::VasicekParameters vasicek{
        0.6, 0.05, 0.015
    };

    const quant::CIRParameters cir{
        0.7, 0.05, 0.12
    };

    const auto vasicek_risk =
        quant::vasicek_swaption_model_sensitivities(
            initial_rate, quote, vasicek);

    const auto cir_risk =
        quant::cir_swaption_model_sensitivities(
            initial_rate, quote, cir);

    std::cout << std::fixed << std::setprecision(6);

    const auto print_risk = [](const char* model,
                               const quant::SwaptionModelSensitivities& risk) {
        std::cout << model << '\n'
                  << "  Price:                    " << risk.price << '\n'
                  << "  Mean-reversion sensitivity: "
                  << risk.mean_reversion_sensitivity << '\n'
                  << "  Long-run-rate sensitivity:  "
                  << risk.long_run_rate_sensitivity << '\n'
                  << "  Volatility sensitivity:     "
                  << risk.volatility_sensitivity << "\n\n";
    };

    std::cout << "Payer swaption model sensitivities\n"
              << "Initial short rate: " << initial_rate << '\n'
              << "Expiry:             " << quote.expiry << '\n'
              << "Fixed rate:         " << quote.fixed_rate << '\n'
              << "Notional:           " << quote.notional << "\n\n";

    print_risk("Vasicek model", vasicek_risk);
    print_risk("CIR model", cir_risk);

    std::cout
        << "Sensitivities are derivatives with respect to model parameters;\n"
        << "they are not yield-curve DV01 measures.\n";

    return 0;
}
