#include "quant/swaption_volatility_curve_ultima.hpp"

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
              [](const VolatilityNode& a, const VolatilityNode& b) {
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

double price_with_volatility_curve(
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

double normalized_ultima(
    double price_plus_two,
    double price_plus_one,
    double price_minus_one,
    double price_minus_two,
    double base_price,
    double bump)
{
    const double numerator =
        price_plus_two - 2.0 * price_plus_one +
        2.0 * price_minus_one - price_minus_two;

    if (!std::isfinite(numerator)) {
        throw std::overflow_error(
            "Non-finite volatility-curve ultima numerator");
    }

    const double denominator =
        2.0 * base_price * bump * bump * bump;

    if (!std::isfinite(denominator) || denominator <= 0.0) {
        throw std::overflow_error(
            "Invalid volatility-curve ultima normalization");
    }

    const double result = numerator / denominator;

    if (!std::isfinite(result)) {
        throw std::overflow_error(
            "Non-finite normalized volatility-curve ultima");
    }

    return result;
}

double calculate_ultima(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& volatility_curve,
    const SwaptionCurveRiskQuote& quote,
    const std::vector<double>& weights,
    double bump,
    double base_price)
{
    const auto plus_two_curve =
        bumped_curve(volatility_curve, weights, 2.0 * bump);
    const auto plus_one_curve =
        bumped_curve(volatility_curve, weights, bump);
    const auto minus_one_curve =
        bumped_curve(volatility_curve, weights, -bump);
    const auto minus_two_curve =
        bumped_curve(volatility_curve, weights, -2.0 * bump);

    const double price_plus_two =
        price_with_volatility_curve(
            yield_curve, plus_two_curve, quote);
    const double price_plus_one =
        price_with_volatility_curve(
            yield_curve, plus_one_curve, quote);
    const double price_minus_one =
        price_with_volatility_curve(
            yield_curve, minus_one_curve, quote);
    const double price_minus_two =
        price_with_volatility_curve(
            yield_curve, minus_two_curve, quote);

    return normalized_ultima(
        price_plus_two, price_plus_one,
        price_minus_one, price_minus_two,
        base_price, bump);
}

} // namespace

SwaptionVolatilityCurveUltimaResult swaption_volatility_curve_ultima(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& volatility_curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionVolatilityCurveUltimaOptions& options)
{
    const double bump = options.volatility_bump_size;

    if (!std::isfinite(bump) || bump <= 0.0) {
        throw std::invalid_argument(
            "Volatility-curve ultima bump must be finite and positive");
    }

    const auto nodes = sorted_nodes(volatility_curve);

    for (const auto& node : nodes) {
        if (node.volatility <= 2.0 * bump) {
            throw std::invalid_argument(
                "Volatility-curve ultima bump must be less than "
                "half of every curve-node volatility");
        }
    }

    const double base_price =
        price_with_volatility_curve(
            yield_curve, volatility_curve, quote);

    if (!std::isfinite(base_price) || base_price <= 0.0) {
        throw std::domain_error(
            "Volatility-curve ultima requires a positive finite "
            "swaption price");
    }

    SwaptionVolatilityCurveUltimaResult result{};
    result.price = base_price;
    result.key_rate_ultimas.resize(
        volatility_curve.maturities.size());

    for (std::size_t i = 0; i < nodes.size(); ++i) {
        const auto weights = key_rate_weights(
            nodes, i, quote.expiry,
            volatility_curve.maturities.size());

        result.key_rate_ultimas[nodes[i].original_index] =
            calculate_ultima(
                yield_curve, volatility_curve, quote,
                weights, bump, base_price);
    }

    const std::vector<double> parallel_weights(
        volatility_curve.maturities.size(), 1.0);

    result.parallel_ultima = calculate_ultima(
        yield_curve, volatility_curve, quote,
        parallel_weights, bump, base_price);

    return result;
}

} // namespace quant
