#include "quant/swaption_curve_convexity.hpp"

#include <iomanip>
#include <iostream>

int main()
{
    const quant::ZeroCouponYieldCurve curve{
        {0.5, 1.0, 2.0, 3.0, 5.0, 7.0, 10.0},
        {0.028, 0.030, 0.032, 0.034, 0.036, 0.037, 0.038}
    };

    const quant::SwaptionCurveRiskQuote black_quote{
        1.0, {2.0, 3.0, 4.0, 5.0},
        0.035, 1'000'000.0,
        quant::SwaptionType::Payer, 0.20,
        quant::SwaptionVolatilityType::Lognormal
    };

    const quant::SwaptionCurveRiskQuote normal_quote{
        1.0, {2.0, 3.0, 4.0, 5.0},
        0.035, 1'000'000.0,
        quant::SwaptionType::Payer, 0.008,
        quant::SwaptionVolatilityType::Normal
    };

    std::cout << std::fixed << std::setprecision(8);

    for (const auto& [name, quote] :
         {std::pair{"Black", black_quote},
          std::pair{"Bachelier", normal_quote}}) {
        const auto result =
            quant::swaption_curve_convexity(curve, quote);

        std::cout << name << " swaption\n"
                  << "  Price: "
                  << result.price << '\n'
                  << "  Parallel effective convexity: "
                  << result.parallel_effective_convexity << '\n'
                  << "  Key-rate effective convexities:\n";

        for (std::size_t i = 0;
             i < result.key_rate_effective_convexities.size(); ++i) {
            std::cout << "    "
                      << curve.maturities[i] << "Y: "
                      << result.key_rate_effective_convexities[i]
                      << '\n';
        }

        std::cout << '\n';
    }

    return 0;
}
