#include "quant/swaption_volatility_curve_cross_vomma.hpp"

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

    const auto result = swaption_volatility_curve_cross_vomma(
        yield_curve, volatility_curve, quote);

    std::cout << std::fixed << std::setprecision(8);
    std::cout << "Swaption volatility-curve cross-vomma\n";
    std::cout << "Price: " << result.price << '\n';
    std::cout << "Parallel vomma: " << result.parallel_vomma << '\n';

    std::cout << "\nNormalized cross-vomma matrix:\n";
    for (const auto& row : result.cross_vommas) {
        for (double value : row) {
            std::cout << std::setw(15) << value;
        }
        std::cout << '\n';
    }

    std::cout << "\nMatrix rows and columns follow original curve-node order.\n";

    return 0;
}
