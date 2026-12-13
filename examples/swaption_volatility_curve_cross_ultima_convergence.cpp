#include "quant/swaption_volatility_curve_cross_ultima.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace {

double interpolate(
    const quant::SwaptionVolatilityCurve& curve,
    double expiry)
{
    if (expiry <= curve.maturities.front())
        return curve.volatilities.front();

    if (expiry >= curve.maturities.back())
        return curve.volatilities.back();

    for (std::size_t i = 1; i < curve.maturities.size(); ++i) {
        if (expiry <= curve.maturities[i]) {
            const double w =
                (expiry - curve.maturities[i - 1]) /
                (curve.maturities[i] - curve.maturities[i - 1]);

            return (1.0 - w) * curve.volatilities[i - 1] +
                   w * curve.volatilities[i];
        }
    }

    throw std::logic_error("Volatility interpolation failed");
}

// Independent five-point scalar-volatility reference.
double scalar_ultima(
    const quant::ZeroCouponYieldCurve& yield_curve,
    const quant::SwaptionVolatilityCurve& volatility_curve,
    const quant::SwaptionCurveRiskQuote& quote,
    double h)
{
    auto scalar_quote = quote;
    scalar_quote.volatility = interpolate(volatility_curve, quote.expiry);

    const double base =
        quant::price_swaption_from_curve(yield_curve, scalar_quote);

    auto price_at = [&](double shift) {
        auto shifted = scalar_quote;
        shifted.volatility += shift;
        return quant::price_swaption_from_curve(yield_curve, shifted);
    };

    const long double numerator =
        static_cast<long double>(price_at(2.0 * h)) -
        2.0L * static_cast<long double>(price_at(h)) +
        2.0L * static_cast<long double>(price_at(-h)) -
        static_cast<long double>(price_at(-2.0 * h));

    return static_cast<double>(
        numerator /
        (2.0L * static_cast<long double>(base) * h * h * h));
}

} // namespace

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

    constexpr std::array<double, 5> bumps{
        2.0e-3, 1.0e-3, 5.0e-4, 2.5e-4, 1.25e-4
    };

    std::cout << std::fixed << std::setprecision(10);
    std::cout << "Swaption volatility-curve cross-ultima convergence\n";
    std::cout << "Expiry: 1.5 years; interpolation weights: 0.5 / 0.5\n\n";

    std::cout
        << std::setw(13) << "Bump"
        << std::setw(15) << "U111"
        << std::setw(15) << "U112"
        << std::setw(15) << "U122"
        << std::setw(15) << "U222"
        << std::setw(17) << "Parallel"
        << std::setw(17) << "Scalar ref."
        << std::setw(15) << "Abs. error"
        << std::setw(15) << "Rel. error"
        << '\n';

    double previous = 0.0;
    bool has_previous = false;

    for (double h : bumps) {
        SwaptionVolatilityCurveCrossUltimaOptions options;
        options.volatility_bump_size = h;

        const auto result = swaption_volatility_curve_cross_ultima(
            yield_curve, volatility_curve, quote, options);

        // Each active node has interpolation weight 0.5.
        // Therefore a node bump of h changes the effective
        // scalar volatility by h/2.
        const double reference =
            scalar_ultima(yield_curve, volatility_curve, quote, 0.5 * h);

        const double absolute_error =
            std::abs(result.parallel_ultima - reference);

        const double relative_error =
            absolute_error / std::max(std::abs(reference), 1.0e-14);

        std::cout
            << std::setw(13) << h
            << std::setw(15) << result.cross_ultimas[1][1][1]
            << std::setw(15) << result.cross_ultimas[1][1][2]
            << std::setw(15) << result.cross_ultimas[1][2][2]
            << std::setw(15) << result.cross_ultimas[2][2][2]
            << std::setw(17) << result.parallel_ultima
            << std::setw(17) << reference
            << std::setw(15) << absolute_error
            << std::setw(15) << relative_error
            << '\n';

        if (has_previous) {
            const double change =
                std::abs(result.parallel_ultima - previous);

            const double relative_change =
                change / std::max(
                    std::abs(result.parallel_ultima), 1.0e-14);

            std::cout << "    change from previous bump: "
                      << "absolute=" << change
                      << ", relative=" << relative_change << '\n';
        }

        previous = result.parallel_ultima;
        has_previous = true;
    }

    std::cout
        << "\nThe scalar reference reprices directly using the interpolated "
           "expiry volatility.\n"
        << "A smaller bump is not necessarily more accurate: "
           "third derivatives amplify floating-point cancellation.\n";

    return 0;
}
