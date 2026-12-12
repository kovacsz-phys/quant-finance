#include "quant/swaption_curve_cross_gamma.hpp"

#include <iomanip>
#include <iostream>
#include <utility>

int main()
{
    const quant::ZeroCouponYieldCurve curve{
        {0.5, 1.0, 2.0, 3.0, 5.0, 7.0, 10.0},
        {0.028, 0.030, 0.032, 0.034, 0.036, 0.037, 0.038}
    };

    const quant::SwaptionCurveRiskQuote black_quote{
        1.0,
        {2.0, 3.0, 4.0, 5.0},
        0.035,
        1'000'000.0,
        quant::SwaptionType::Payer,
        0.20,
        quant::SwaptionVolatilityType::Lognormal
    };

    const quant::SwaptionCurveRiskQuote normal_quote{
        1.0,
        {2.0, 3.0, 4.0, 5.0},
        0.035,
        1'000'000.0,
        quant::SwaptionType::Payer,
        0.008,
        quant::SwaptionVolatilityType::Normal
    };

    std::cout << std::fixed << std::setprecision(8);

    for (const auto& [name, quote] :
         {std::pair{"Black", black_quote},
          std::pair{"Bachelier", normal_quote}}) {

        const auto result =
            quant::swaption_curve_cross_gamma(curve, quote);

        std::cout << name << " swaption\n";
        std::cout << "  Price: "
                  << result.price << '\n';
        std::cout << "  Parallel effective convexity: "
                  << result.parallel_effective_convexity << '\n';

        std::cout << "  Key-rate cross-gamma matrix:\n";

        std::cout << "        ";
        for (double maturity : curve.maturities) {
            std::cout << std::setw(13) << maturity;
        }
        std::cout << '\n';

        for (std::size_t i = 0;
             i < curve.maturities.size(); ++i) {
            std::cout << std::setw(6) << curve.maturities[i] << "Y ";

            for (double value :
                 result.key_rate_cross_gammas[i]) {
                std::cout << std::setw(13) << value;
            }
            std::cout << '\n';
        }

        double matrix_sum = 0.0;
        for (const auto& row : result.key_rate_cross_gammas) {
            for (double value : row) {
                matrix_sum += value;
            }
        }

        std::cout << "  Sum of matrix entries: "
                  << matrix_sum << "\n\n";
    }

    return 0;
}
