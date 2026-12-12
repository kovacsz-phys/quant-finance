#include "quant/swaption_curve_duration.hpp"

#include <iomanip>
#include <iostream>
#include <numeric>

int main()
{
    using namespace quant;

    const ZeroCouponYieldCurve curve{
        {0.5, 1.0, 2.0, 3.0, 5.0, 7.0, 10.0},
        {0.028, 0.030, 0.032, 0.034, 0.036, 0.037, 0.038}
    };

    const SwaptionCurveRiskQuote black_quote{
        1.0,
        {2.0, 3.0, 4.0, 5.0},
        0.035,
        1'000'000.0,
        SwaptionType::Payer,
        0.20,
        SwaptionVolatilityType::Lognormal
    };

    SwaptionCurveRiskQuote normal_quote = black_quote;
    normal_quote.volatility = 0.008;
    normal_quote.volatility_type = SwaptionVolatilityType::Normal;

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "Swaption Effective-Duration Analytics\n";
    std::cout << "======================================\n\n";

    auto print_result = [&](const char* title,
                            const SwaptionCurveRiskQuote& quote)
    {
        const auto result = swaption_curve_duration(curve, quote);

        const double aggregate = std::accumulate(
            result.key_rate_effective_durations.begin(),
            result.key_rate_effective_durations.end(),
            0.0);

        std::cout << title << '\n';
        std::cout << std::string(45, '-') << '\n';
        std::cout << "Swaption price:              "
                  << result.price << '\n';
        std::cout << "Parallel effective duration: "
                  << result.parallel_effective_duration
                  << " years\n\n";

        std::cout << "Key-rate effective durations\n";
        std::cout << "Maturity (years)       Duration (years)\n";

        for (std::size_t i = 0;
             i < curve.maturities.size(); ++i) {
            std::cout << std::setw(12) << curve.maturities[i]
                      << std::setw(24)
                      << result.key_rate_effective_durations[i]
                      << '\n';
        }

        std::cout << "\nAggregate key-rate duration: "
                  << aggregate << " years\n";
        std::cout << "Difference from parallel:    "
                  << aggregate - result.parallel_effective_duration
                  << " years\n\n";
    };

    print_result("Black lognormal volatility", black_quote);
    print_result("Bachelier normal volatility", normal_quote);

    return 0;
}
