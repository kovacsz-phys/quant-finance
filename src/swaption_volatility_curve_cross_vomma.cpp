#include "quant/swaption_volatility_curve_cross_vomma.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

namespace quant {
namespace {

using IndexedNode = std::pair<double, double>;

std::vector<IndexedNode> sorted_nodes(
    const SwaptionVolatilityCurve& curve)
{
    if (curve.maturities.size() != curve.volatilities.size() ||
        curve.maturities.size() < 2) {
        throw std::invalid_argument(
            "Volatility curve requires at least two matching points");
    }

    std::vector<IndexedNode> nodes;
    nodes.reserve(curve.maturities.size());

    for (std::size_t i = 0; i < curve.maturities.size(); ++i) {
        const double maturity = curve.maturities[i];
        const double volatility = curve.volatilities[i];

        if (!std::isfinite(maturity) || maturity <= 0.0 ||
            !std::isfinite(volatility) || volatility <= 0.0) {
            throw std::invalid_argument(
                "Volatility-curve maturities and volatilities "
                "must be finite and positive");
        }

        nodes.emplace_back(maturity, volatility);
    }

    std::sort(nodes.begin(), nodes.end());

    for (std::size_t i = 1; i < nodes.size(); ++i) {
        if (nodes[i].first == nodes[i - 1].first) {
            throw std::invalid_argument(
                "Volatility-curve maturities must be distinct");
        }
    }

    return nodes;
}

double interpolate_volatility(
    const std::vector<IndexedNode>& nodes,
    double maturity)
{
    if (!std::isfinite(maturity) || maturity < 0.0) {
        throw std::invalid_argument(
            "Volatility interpolation maturity must be finite "
            "and non-negative");
    }

    if (maturity <= nodes.front().first) {
        return nodes.front().second;
    }

    if (maturity >= nodes.back().first) {
        return nodes.back().second;
    }

    const auto upper = std::upper_bound(
        nodes.begin(), nodes.end(), maturity,
        [](double value, const IndexedNode& node) {
            return value < node.first;
        });

    const auto lower = upper - 1;
    const double weight =
        (maturity - lower->first) / (upper->first - lower->first);

    return lower->second + weight * (upper->second - lower->second);
}

double price_with_curve(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& volatility_curve,
    const SwaptionCurveRiskQuote& quote)
{
    const auto nodes = sorted_nodes(volatility_curve);
    auto adjusted_quote = quote;
    adjusted_quote.volatility =
        interpolate_volatility(nodes, quote.expiry);

    return price_swaption_from_curve(yield_curve, adjusted_quote);
}

SwaptionVolatilityCurve bumped_curve(
    const SwaptionVolatilityCurve& curve,
    std::size_t first,
    double first_bump,
    std::size_t second,
    double second_bump)
{
    auto bumped = curve;
    bumped.volatilities[first] += first_bump;

    if (first != second) {
        bumped.volatilities[second] += second_bump;
    }

    return bumped;
}

double checked_normalized_value(
    long double numerator,
    double base_price,
    double denominator_scale)
{
    const long double denominator =
        static_cast<long double>(base_price) * denominator_scale;

    if (!std::isfinite(numerator) ||
        !std::isfinite(denominator) || denominator <= 0.0L) {
        throw std::overflow_error(
            "Invalid cross-vomma finite-difference normalization");
    }

    const double value = static_cast<double>(numerator / denominator);

    if (!std::isfinite(value)) {
        throw std::overflow_error(
            "Non-finite normalized volatility-curve cross-vomma");
    }

    return value;
}

double diagonal_vomma(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    std::size_t node,
    double bump,
    double base_price)
{
    const auto up = bumped_curve(curve, node, bump, node, 0.0);
    const auto down = bumped_curve(curve, node, -bump, node, 0.0);

    const double price_up = price_with_curve(yield_curve, up, quote);
    const double price_down = price_with_curve(yield_curve, down, quote);

    const long double numerator =
        static_cast<long double>(price_up) -
        2.0L * static_cast<long double>(base_price) +
        static_cast<long double>(price_down);

    return checked_normalized_value(
        numerator, base_price,
        static_cast<double>(bump) * bump);
}

double mixed_vomma(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    std::size_t first,
    std::size_t second,
    double bump,
    double base_price)
{
    const auto pp = bumped_curve(curve, first, bump, second, bump);
    const auto pm = bumped_curve(curve, first, bump, second, -bump);
    const auto mp = bumped_curve(curve, first, -bump, second, bump);
    const auto mm = bumped_curve(curve, first, -bump, second, -bump);

    const double price_pp = price_with_curve(yield_curve, pp, quote);
    const double price_pm = price_with_curve(yield_curve, pm, quote);
    const double price_mp = price_with_curve(yield_curve, mp, quote);
    const double price_mm = price_with_curve(yield_curve, mm, quote);

    const long double numerator =
        static_cast<long double>(price_pp) -
        static_cast<long double>(price_pm) -
        static_cast<long double>(price_mp) +
        static_cast<long double>(price_mm);

    return checked_normalized_value(
        numerator, base_price,
        4.0 * static_cast<double>(bump) * bump);
}

} // namespace

SwaptionVolatilityCurveCrossVommaResult
swaption_volatility_curve_cross_vomma(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& volatility_curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionVolatilityCurveCrossVommaOptions& options)
{
    const double bump = options.volatility_bump_size;

    if (!std::isfinite(bump) || bump <= 0.0) {
        throw std::invalid_argument(
            "Cross-vomma bump must be finite and positive");
    }

    const auto nodes = sorted_nodes(volatility_curve);

    for (const auto& node : nodes) {
        if (node.second <= bump) {
            throw std::invalid_argument(
                "Cross-vomma bump must be smaller than every "
                "curve-node volatility");
        }
    }

    const double base_price =
        price_with_curve(yield_curve, volatility_curve, quote);

    if (!std::isfinite(base_price) || base_price <= 0.0) {
        throw std::domain_error(
            "Cross-vomma requires a positive finite swaption price");
    }

    const std::size_t size = volatility_curve.volatilities.size();

    SwaptionVolatilityCurveCrossVommaResult result{};
    result.price = base_price;
    result.cross_vommas.assign(
        size, std::vector<double>(size, 0.0));

    for (std::size_t i = 0; i < size; ++i) {
        result.cross_vommas[i][i] = diagonal_vomma(
            yield_curve, volatility_curve, quote,
            i, bump, base_price);

        for (std::size_t j = i + 1; j < size; ++j) {
            const double value = mixed_vomma(
                yield_curve, volatility_curve, quote,
                i, j, bump, base_price);

            result.cross_vommas[i][j] = value;
            result.cross_vommas[j][i] = value;
        }
    }

    long double parallel_sum = 0.0L;

    for (const auto& row : result.cross_vommas) {
        for (double value : row) {
            parallel_sum += static_cast<long double>(value);
        }
    }

    result.parallel_vomma = static_cast<double>(parallel_sum);

    if (!std::isfinite(result.parallel_vomma)) {
        throw std::overflow_error(
            "Non-finite parallel volatility-curve vomma");
    }

    return result;
}

} // namespace quant
