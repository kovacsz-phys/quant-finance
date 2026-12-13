#include "quant/swaption_volatility_curve_jerk.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace quant {
namespace {

struct VolatilityNode {
    double maturity;
    double volatility;
    std::size_t original_index;
};

std::vector<VolatilityNode> sorted_nodes(
    const SwaptionVolatilityCurve& curve)
{
    if (curve.maturities.size() != curve.volatilities.size() ||
        curve.maturities.size() < 2) {
        throw std::invalid_argument(
            "Volatility curve requires at least two matching points");
    }

    std::vector<VolatilityNode> nodes;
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

        nodes.push_back({maturity, volatility, i});
    }

    std::sort(nodes.begin(), nodes.end(),
              [](const auto& a, const auto& b) {
                  return a.maturity < b.maturity;
              });

    for (std::size_t i = 1; i < nodes.size(); ++i) {
        if (nodes[i].maturity == nodes[i - 1].maturity) {
            throw std::invalid_argument(
                "Volatility-curve maturities must be distinct");
        }
    }

    return nodes;
}

double interpolated_volatility(
    const std::vector<VolatilityNode>& nodes,
    double maturity)
{
    if (!std::isfinite(maturity) || maturity < 0.0) {
        throw std::invalid_argument(
            "Volatility interpolation maturity must be finite "
            "and non-negative");
    }

    if (maturity <= nodes.front().maturity) {
        return nodes.front().volatility;
    }

    if (maturity >= nodes.back().maturity) {
        return nodes.back().volatility;
    }

    const auto upper = std::upper_bound(
        nodes.begin(), nodes.end(), maturity,
        [](double value, const VolatilityNode& node) {
            return value < node.maturity;
        });

    const auto lower = upper - 1;
    const double weight =
        (maturity - lower->maturity) /
        (upper->maturity - lower->maturity);

    return lower->volatility +
           weight * (upper->volatility - lower->volatility);
}

std::vector<double> key_rate_weights(
    const std::vector<VolatilityNode>& nodes,
    std::size_t sorted_index,
    double expiry,
    std::size_t number_of_nodes)
{
    std::vector<double> weights(number_of_nodes, 0.0);

    if (expiry <= nodes.front().maturity) {
        if (sorted_index == 0) {
            weights[nodes.front().original_index] = 1.0;
        }
        return weights;
    }

    if (expiry >= nodes.back().maturity) {
        if (sorted_index == nodes.size() - 1) {
            weights[nodes.back().original_index] = 1.0;
        }
        return weights;
    }

    const auto upper = std::upper_bound(
        nodes.begin(), nodes.end(), expiry,
        [](double value, const VolatilityNode& node) {
            return value < node.maturity;
        });

    const std::size_t right =
        static_cast<std::size_t>(upper - nodes.begin());
    const std::size_t left = right - 1;

    if (sorted_index == left || sorted_index == right) {
        weights[nodes[sorted_index].original_index] = 1.0;
    }

    return weights;
}

SwaptionVolatilityCurve bumped_curve(
    const SwaptionVolatilityCurve& curve,
    const std::vector<double>& weights,
    double bump)
{
    SwaptionVolatilityCurve bumped = curve;

    for (std::size_t i = 0; i < bumped.volatilities.size(); ++i) {
        bumped.volatilities[i] += bump * weights[i];
    }

    return bumped;
}

double price_with_curve(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& volatility_curve,
    const SwaptionCurveRiskQuote& quote)
{
    const auto nodes = sorted_nodes(volatility_curve);

    auto adjusted_quote = quote;
    adjusted_quote.volatility =
        interpolated_volatility(nodes, quote.expiry);

    return price_swaption_from_curve(yield_curve, adjusted_quote);
}

double normalized_jerk(
    double minus_three,
    double minus_two,
    double minus_one,
    double base_price,
    double plus_one,
    double plus_two,
    double plus_three,
    double bump)
{
    const long double numerator =
        static_cast<long double>(minus_three) -
        6.0L * static_cast<long double>(minus_two) +
        15.0L * static_cast<long double>(minus_one) -
        20.0L * static_cast<long double>(base_price) +
        15.0L * static_cast<long double>(plus_one) -
        6.0L * static_cast<long double>(plus_two) +
        static_cast<long double>(plus_three);

    const long double h = static_cast<long double>(bump);
    const long double h2 = h * h;
    const long double denominator =
        static_cast<long double>(base_price) *
        h2 * h2 * h2;

    if (!std::isfinite(numerator)) {
        throw std::overflow_error(
            "Non-finite volatility-curve jerk numerator");
    }

    if (!std::isfinite(denominator) || denominator <= 0.0L) {
        throw std::overflow_error(
            "Invalid volatility-curve jerk normalization");
    }

    const double result =
        static_cast<double>(numerator / denominator);

    if (!std::isfinite(result)) {
        throw std::overflow_error(
            "Non-finite normalized volatility-curve jerk");
    }

    return result;
}

double calculate_jerk(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    const std::vector<double>& weights,
    double bump,
    double base_price)
{
    const double p_minus_three = price_with_curve(
        yield_curve, bumped_curve(curve, weights, -3.0 * bump), quote);

    const double p_minus_two = price_with_curve(
        yield_curve, bumped_curve(curve, weights, -2.0 * bump), quote);

    const double p_minus_one = price_with_curve(
        yield_curve, bumped_curve(curve, weights, -bump), quote);

    const double p_plus_one = price_with_curve(
        yield_curve, bumped_curve(curve, weights, bump), quote);

    const double p_plus_two = price_with_curve(
        yield_curve, bumped_curve(curve, weights, 2.0 * bump), quote);

    const double p_plus_three = price_with_curve(
        yield_curve, bumped_curve(curve, weights, 3.0 * bump), quote);

    return normalized_jerk(
        p_minus_three, p_minus_two, p_minus_one,
        base_price, p_plus_one, p_plus_two, p_plus_three,
        bump);
}

} // namespace

SwaptionVolatilityCurveJerkResult swaption_volatility_curve_jerk(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& volatility_curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionVolatilityCurveJerkOptions& options)
{
    const double bump = options.volatility_bump_size;

    if (!std::isfinite(bump) || bump <= 0.0) {
        throw std::invalid_argument(
            "Volatility-curve jerk bump must be finite and positive");
    }

    const auto nodes = sorted_nodes(volatility_curve);

    for (const auto& node : nodes) {
        if (node.volatility <= 3.0 * bump) {
            throw std::invalid_argument(
                "Volatility-curve jerk bump must be less than "
                "one third of every curve-node volatility");
        }
    }

    const double base_price =
        price_with_curve(yield_curve, volatility_curve, quote);

    if (!std::isfinite(base_price) || base_price <= 0.0) {
        throw std::domain_error(
            "Volatility-curve jerk requires a positive finite "
            "swaption price");
    }

    SwaptionVolatilityCurveJerkResult result{};
    result.price = base_price;
    result.key_rate_jerks.resize(volatility_curve.maturities.size());

    for (std::size_t i = 0; i < nodes.size(); ++i) {
        const auto weights = key_rate_weights(
            nodes, i, quote.expiry,
            volatility_curve.maturities.size());

        result.key_rate_jerks[nodes[i].original_index] =
            calculate_jerk(
                yield_curve, volatility_curve, quote,
                weights, bump, base_price);
    }

    const std::vector<double> parallel_weights(
        volatility_curve.maturities.size(), 1.0);

    result.parallel_jerk = calculate_jerk(
        yield_curve, volatility_curve, quote,
        parallel_weights, bump, base_price);

    return result;
}

} // namespace quant
