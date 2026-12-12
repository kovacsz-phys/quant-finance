#include "quant/swaption_curve_cross_gamma.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace quant {
namespace {

double key_weight(const std::vector<double>& maturities,
                  std::size_t index, double t)
{
    if (t <= maturities.front()) {
        return index == 0 ? 1.0 : 0.0;
    }

    if (t >= maturities.back()) {
        return index + 1 == maturities.size() ? 1.0 : 0.0;
    }

    const auto upper = std::upper_bound(
        maturities.begin(), maturities.end(), t);

    const std::size_t right =
        static_cast<std::size_t>(upper - maturities.begin());
    const std::size_t left = right - 1;

    const double weight =
        (t - maturities[left]) /
        (maturities[right] - maturities[left]);

    if (index == left) return 1.0 - weight;
    if (index == right) return weight;
    return 0.0;
}

ZeroCouponYieldCurve bumped_curve(
    const ZeroCouponYieldCurve& curve,
    const std::vector<double>& bump_weights,
    double bump)
{
    ZeroCouponYieldCurve result = curve;

    for (std::size_t i = 0; i < result.maturities.size(); ++i) {
        result.continuously_compounded_yields[i] +=
            bump * bump_weights[i];
    }

    return result;
}

std::vector<double> key_weights(
    const ZeroCouponYieldCurve& curve,
    const std::vector<double>& sorted_maturities,
    std::size_t sorted_index)
{
    std::vector<double> weights(curve.maturities.size());

    for (std::size_t i = 0; i < curve.maturities.size(); ++i) {
        weights[i] = key_weight(
            sorted_maturities, sorted_index, curve.maturities[i]);
    }

    return weights;
}

double checked_result(double numerator, double normalization)
{
    if (!std::isfinite(numerator)) {
        throw std::overflow_error(
            "Non-finite cross-gamma finite-difference numerator");
    }

    const double value = numerator / normalization;

    if (!std::isfinite(value)) {
        throw std::overflow_error(
            "Non-finite swaption cross-gamma");
    }

    return value;
}

} // namespace

SwaptionCurveCrossGammaResult swaption_curve_cross_gamma(
    const ZeroCouponYieldCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionCurveRiskOptions& options)
{
    const double bump = options.bump_size;

    if (!std::isfinite(bump) || bump <= 0.0) {
        throw std::invalid_argument(
            "Cross-gamma bump must be finite and positive");
    }

    const double price = price_swaption_from_curve(curve, quote);

    if (!std::isfinite(price) || price <= 0.0) {
        throw std::domain_error(
            "Cross-gamma requires a positive finite swaption price");
    }

    const double normalization = price * bump * bump;

    if (!std::isfinite(normalization) || normalization <= 0.0) {
        throw std::overflow_error(
            "Invalid cross-gamma normalization");
    }

    std::vector<double> sorted_maturities = curve.maturities;
    std::sort(sorted_maturities.begin(), sorted_maturities.end());

    const std::size_t n = curve.maturities.size();

    std::vector<std::vector<double>> weights(
        n, std::vector<double>(curve.maturities.size()));

    for (std::size_t i = 0; i < n; ++i) {
        const auto it = std::lower_bound(
            sorted_maturities.begin(), sorted_maturities.end(),
            curve.maturities[i]);

        const std::size_t sorted_index =
            static_cast<std::size_t>(
                it - sorted_maturities.begin());

        weights[i] = key_weights(
            curve, sorted_maturities, sorted_index);
    }

    SwaptionCurveCrossGammaResult result{};
    result.price = price;
    result.key_rate_cross_gammas.assign(
        n, std::vector<double>(n, 0.0));

    // Diagonal: central second difference.
    for (std::size_t i = 0; i < n; ++i) {
        const auto up = bumped_curve(
            curve, weights[i], bump);
        const auto down = bumped_curve(
            curve, weights[i], -bump);

        const double up_price =
            price_swaption_from_curve(up, quote);
        const double down_price =
            price_swaption_from_curve(down, quote);

        result.key_rate_cross_gammas[i][i] =
            checked_result(
                up_price - 2.0 * price + down_price,
                normalization);
    }

    // Off-diagonal: four-point central mixed derivative.
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
            std::vector<double> weights_pp(n);
            std::vector<double> weights_pm(n);
            std::vector<double> weights_mp(n);
            std::vector<double> weights_mm(n);

            for (std::size_t k = 0; k < n; ++k) {
                weights_pp[k] = weights[i][k] + weights[j][k];
                weights_pm[k] = weights[i][k] - weights[j][k];
                weights_mp[k] = -weights[i][k] + weights[j][k];
                weights_mm[k] = -weights[i][k] - weights[j][k];
            }

            const double v_pp = price_swaption_from_curve(
                bumped_curve(curve,
                             weights_pp, bump), quote);
            const double v_pm = price_swaption_from_curve(
                bumped_curve(curve,
                             weights_pm, bump), quote);
            const double v_mp = price_swaption_from_curve(
                bumped_curve(curve,
                             weights_mp, bump), quote);
            const double v_mm = price_swaption_from_curve(
                bumped_curve(curve,
                             weights_mm, bump), quote);

            const double gamma = checked_result(
                v_pp - v_pm - v_mp + v_mm,
                4.0 * normalization);

            result.key_rate_cross_gammas[i][j] = gamma;
            result.key_rate_cross_gammas[j][i] = gamma;
        }
    }

    // Independent parallel second difference.
    auto parallel_weights = std::vector<double>(n, 1.0);

    const auto parallel_up = bumped_curve(
        curve, parallel_weights, bump);
    const auto parallel_down = bumped_curve(
        curve, parallel_weights, -bump);

    result.parallel_effective_convexity = checked_result(
        price_swaption_from_curve(parallel_up, quote)
            - 2.0 * price
            + price_swaption_from_curve(parallel_down, quote),
        normalization);

    return result;
}

} // namespace quant
