#include "quant/swaption_curve_convexity.hpp"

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
    const std::vector<double>& sorted_maturities,
    double bump,
    int key_index = -1)
{
    ZeroCouponYieldCurve result = curve;

    for (std::size_t i = 0; i < result.maturities.size(); ++i) {
        const double weight = key_index < 0
            ? 1.0
            : key_weight(sorted_maturities,
                         static_cast<std::size_t>(key_index),
                         result.maturities[i]);

        result.continuously_compounded_yields[i] += bump * weight;
    }

    return result;
}

double effective_convexity(
    double price_up, double price, double price_down,
    double normalization)
{
    const double numerator = price_up - 2.0 * price + price_down;

    if (!std::isfinite(numerator)) {
        throw std::overflow_error(
            "Non-finite convexity finite-difference numerator");
    }

    const double result = numerator / normalization;

    if (!std::isfinite(result)) {
        throw std::overflow_error(
            "Non-finite effective convexity");
    }

    return result;
}

} // namespace

SwaptionCurveConvexityResult swaption_curve_convexity(
    const ZeroCouponYieldCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionCurveRiskOptions& options)
{
    if (!std::isfinite(options.bump_size) ||
        options.bump_size <= 0.0) {
        throw std::invalid_argument(
            "Convexity bump must be finite and positive");
    }

    const double price = price_swaption_from_curve(curve, quote);

    if (!std::isfinite(price) || price <= 0.0) {
        throw std::domain_error(
            "Effective convexity requires a positive finite swaption price");
    }

    const double bump = options.bump_size;
    const double normalization = price * bump * bump;

    if (!std::isfinite(normalization) || normalization <= 0.0) {
        throw std::overflow_error(
            "Invalid effective-convexity normalization");
    }

    std::vector<double> sorted_maturities = curve.maturities;
    std::sort(sorted_maturities.begin(), sorted_maturities.end());

    const auto parallel_up = bumped_curve(
        curve, sorted_maturities, bump);
    const auto parallel_down = bumped_curve(
        curve, sorted_maturities, -bump);

    const double parallel_up_price =
        price_swaption_from_curve(parallel_up, quote);
    const double parallel_down_price =
        price_swaption_from_curve(parallel_down, quote);

    SwaptionCurveConvexityResult result{};
    result.price = price;
    result.parallel_effective_convexity =
        effective_convexity(
            parallel_up_price, price, parallel_down_price,
            normalization);

    result.key_rate_effective_convexities.resize(
        curve.maturities.size());

    for (std::size_t i = 0; i < curve.maturities.size(); ++i) {
        const auto it = std::lower_bound(
            sorted_maturities.begin(), sorted_maturities.end(),
            curve.maturities[i]);

        const int sorted_index =
            static_cast<int>(it - sorted_maturities.begin());

        const auto up = bumped_curve(
            curve, sorted_maturities, bump, sorted_index);
        const auto down = bumped_curve(
            curve, sorted_maturities, -bump, sorted_index);

        result.key_rate_effective_convexities[i] =
            effective_convexity(
                price_swaption_from_curve(up, quote),
                price,
                price_swaption_from_curve(down, quote),
                normalization);
    }

    return result;
}

} // namespace quant
