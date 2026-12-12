#include "quant/swaption_volatility_curve_color.hpp"

#include <iomanip>
#include <iostream>

int main()
{
    using namespace quant;

    const ZeroCouponYieldCurve yield_curve{
        {0.5, 1.0, 2.0, 5.0, 10.0},
        {0.030, 0.032, 0.035, 0.040, 0.042}
    };

    const SwaptionVolatilityCurve volatility_curve{
        {0.5, 1.0, 2.0, 5.0, 10.0},
        {0.18, 0.19, 0.20, 0.21, 0.22}
    };

    const SwaptionCurveRiskQuote quote{
        1.5,
        {2.0, 3.0, 4.0, 5.0},
        0.04,
        1'000'000.0,
        SwaptionType::Payer,
        0.20,
        SwaptionVolatilityType::Lognormal
    };

    const auto result = swaption_volatility_curve_color(
        yield_curve, volatility_curve, quote);

    std::cout << std::fixed << std::setprecision(8);
    std::cout << "Swaption volatility-curve color\n";
    std::cout << "Price: " << result.price << '\n';
    std::cout << "Parallel normalized color: "
              << result.parallel_color << '\n';

    std::cout << "Key-rate normalized colors:\n";

    for (std::size_t i = 0;
         i < result.key_rate_colors.size(); ++i) {
        std::cout << "  Node " << i
                  << " (maturity " << volatility_curve.maturities[i]
                  << "): " << result.key_rate_colors[i] << '\n';
    }

    return 0;
}
