#include "quant/swaption_curve_cross_vanna.hpp"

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

std::vector<double> make_key_weights(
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

ZeroCouponYieldCurve bumped_curve(
    const ZeroCouponYieldCurve& curve,
    const std::vector<double>& weights,
    double bump)
{
    ZeroCouponYieldCurve result = curve;

    for (std::size_t i = 0; i < result.maturities.size(); ++i) {
        result.continuously_compounded_yields[i] +=
            bump * weights[i];
    }

    return result;
}

double checked_cross_vanna(
    double numerator, double curve_bump,
    double volatility_bump, double price)
{
    if (!std::isfinite(numerator)) {
        throw std::overflow_error(
            "Non-finite cross-vanna finite-difference numerator");
    }

    const double denominator =
        4.0 * curve_bump * volatility_bump * price;

    if (!std::isfinite(denominator) || denominator <= 0.0) {
        throw std::overflow_error(
            "Invalid swaption cross-vanna normalization");
    }

    const double value = numerator / denominator;

    if (!std::isfinite(value)) {
        throw std::overflow_error(
            "Non-finite swaption cross-vanna");
    }

    return value;
}

double calculate_cross_vanna(
    const ZeroCouponYieldCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    const std::vector<double>& weights,
    double curve_bump,
    double volatility_bump,
    double base_price)
{
    const auto curve_up =
        bumped_curve(curve, weights, curve_bump);
    const auto curve_down =
        bumped_curve(curve, weights, -curve_bump);

    auto vol_up_quote = quote;
    auto vol_down_quote = quote;
    vol_up_quote.volatility += volatility_bump;
    vol_down_quote.volatility -= volatility_bump;

    const double v_pp =
        price_swaption_from_curve(curve_up, vol_up_quote);
    const double v_pm =
        price_swaption_from_curve(curve_up, vol_down_quote);
    const double v_mp =
        price_swaption_from_curve(curve_down, vol_up_quote);
    const double v_mm =
        price_swaption_from_curve(curve_down, vol_down_quote);

    return checked_cross_vanna(
        v_pp - v_pm - v_mp + v_mm,
        curve_bump, volatility_bump, base_price);
}

} // namespace

SwaptionCurveCrossVannaResult swaption_curve_cross_vanna(
    const ZeroCouponYieldCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionCurveCrossVannaOptions& options)
{
    const double curve_bump = options.curve_bump_size;
    const double volatility_bump = options.volatility_bump_size;

    if (!std::isfinite(curve_bump) || curve_bump <= 0.0) {
        throw std::invalid_argument(
            "Cross-vanna curve bump must be finite and positive");
    }

    if (!std::isfinite(volatility_bump) ||
        volatility_bump <= 0.0) {
        throw std::invalid_argument(
            "Cross-vanna volatility bump must be finite and positive");
    }

    if (!std::isfinite(quote.volatility) ||
        quote.volatility <= volatility_bump) {
        throw std::invalid_argument(
            "Cross-vanna volatility bump must be smaller than "
            "the quoted volatility");
    }

    const double price = price_swaption_from_curve(curve, quote);

    if (!std::isfinite(price) || price <= 0.0) {
        throw std::domain_error(
            "Cross-vanna requires a positive finite swaption price");
    }

    std::vector<double> sorted_maturities = curve.maturities;
    std::sort(sorted_maturities.begin(), sorted_maturities.end());

    const std::size_t n = curve.maturities.size();

    SwaptionCurveCrossVannaResult result{};
    result.price = price;
    result.key_rate_cross_vannas.resize(n);

    // Return key-rate sensitivities in the curve's original node order.
    for (std::size_t i = 0; i < n; ++i) {
        const auto it = std::lower_bound(
            sorted_maturities.begin(), sorted_maturities.end(),
            curve.maturities[i]);

        const std::size_t sorted_index =
            static_cast<std::size_t>(
                it - sorted_maturities.begin());

        const auto weights = make_key_weights(
            curve, sorted_maturities, sorted_index);

        result.key_rate_cross_vannas[i] =
            calculate_cross_vanna(
                curve, quote, weights,
                curve_bump, volatility_bump, price);
    }

    const std::vector<double> parallel_weights(n, 1.0);

    result.parallel_cross_vanna = calculate_cross_vanna(
        curve, quote, parallel_weights,
        curve_bump, volatility_bump, price);

    return result;
}

} // namespace quant
