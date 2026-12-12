#include "quant/swaption_curve_risk.hpp"

#include <iomanip>
#include <iostream>
#include <vector>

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

    std::cout << "Swaption Yield-Curve Risk Analytics\n";
    std::cout << "===================================\n\n";

    std::cout << "Zero-coupon yield curve\n";
    std::cout << "Maturity       Zero yield       Discount factor\n";

    for (std::size_t i = 0; i < curve.maturities.size(); ++i) {
        const double maturity = curve.maturities[i];

        std::cout << std::setw(8) << maturity
                  << std::setw(17)
                  << curve.continuously_compounded_yields[i]
                  << std::setw(19)
                  << discount_factor_from_curve(curve, maturity)
                  << '\n';
    }

    std::cout << "\nSwaption contract\n";
    std::cout << "Expiry:       " << black_quote.expiry << " years\n";
    std::cout << "Fixed rate:   " << black_quote.fixed_rate << '\n';
    std::cout << "Notional:     " << black_quote.notional << '\n';
    std::cout << "Payments:     ";

    for (double t : black_quote.payment_times)
        std::cout << t << " ";

    std::cout << "years\n\n";

    auto print_result = [&](const char* title,
                            const SwaptionCurveRiskQuote& quote)
    {
        const double price = price_swaption_from_curve(curve, quote);
        const auto risk = swaption_curve_risk(curve, quote);

        std::cout << title << '\n';
        std::cout << std::string(40, '-') << '\n';
        std::cout << "Price:                  " << price << '\n';
        std::cout << "Parallel DV01:          "
                  << risk.parallel_dv01 << '\n';

        std::cout << "\nKey-rate DV01\n";
        std::cout << "Maturity                 DV01\n";

        for (std::size_t i = 0; i < curve.maturities.size(); ++i) {
            std::cout << std::setw(8) << curve.maturities[i]
                      << std::setw(24) << risk.key_rate_dv01[i]
                      << '\n';
        }

        double aggregate = 0.0;

        for (double value : risk.key_rate_dv01)
            aggregate += value;

        std::cout << "Aggregate key-rate DV01: "
                  << aggregate << '\n';
        std::cout << "Difference from parallel: "
                  << aggregate - risk.parallel_dv01 << "\n\n";
    };

    print_result("Black lognormal volatility", black_quote);
    print_result("Bachelier normal volatility", normal_quote);

    return 0;
}
