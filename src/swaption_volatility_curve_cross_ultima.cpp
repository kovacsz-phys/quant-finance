#include "quant/swaption_volatility_curve_cross_ultima.hpp"

#include <algorithm>
#include <array>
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

struct InterpolationSupport {
    std::array<std::size_t, 2> indices{};
    std::array<double, 2> weights{};
    std::size_t count = 0;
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

InterpolationSupport interpolation_support(
    const std::vector<VolatilityNode>& nodes,
    double maturity)
{
    if (!std::isfinite(maturity) || maturity < 0.0) {
        throw std::invalid_argument(
            "Volatility interpolation maturity must be finite "
            "and non-negative");
    }

    InterpolationSupport support;

    // Flat extrapolation: only one node is active.
    if (maturity <= nodes.front().maturity) {
        support.indices[0] = nodes.front().original_index;
        support.weights[0] = 1.0;
        support.count = 1;
        return support;
    }

    if (maturity >= nodes.back().maturity) {
        support.indices[0] = nodes.back().original_index;
        support.weights[0] = 1.0;
        support.count = 1;
        return support;
    }

    const auto upper = std::upper_bound(
        nodes.begin(), nodes.end(), maturity,
        [](double value, const VolatilityNode& node) {
            return value < node.maturity;
        });

    const auto lower = upper - 1;

    const double upper_weight =
        (maturity - lower->maturity) /
        (upper->maturity - lower->maturity);

    const double lower_weight = 1.0 - upper_weight;

    support.indices[0] = lower->original_index;
    support.weights[0] = lower_weight;
    support.count = 1;

    // At an exact curve node, the upper-node weight is zero.
    if (upper_weight > 0.0) {
        support.indices[1] = upper->original_index;
        support.weights[1] = upper_weight;
        support.count = 2;
    }

    return support;
}

double supported_volatility(
    const SwaptionVolatilityCurve& curve,
    const InterpolationSupport& support)
{
    double volatility = 0.0;

    for (std::size_t i = 0; i < support.count; ++i) {
        volatility += support.weights[i] *
                      curve.volatilities[support.indices[i]];
    }

    return volatility;
}

class SupportedSwaptionPricer {
public:
    SupportedSwaptionPricer(
        const ZeroCouponYieldCurve& yield_curve,
        const SwaptionCurveRiskQuote& quote,
        double base_volatility)
        : yield_curve_(yield_curve),
          quote_(quote)
    {
        quote_.volatility = base_volatility;
    }

    double price(double volatility_shift = 0.0) const
    {
        auto adjusted_quote = quote_;
        adjusted_quote.volatility += volatility_shift;

        return price_swaption_from_curve(
            yield_curve_, adjusted_quote);
    }

private:
    const ZeroCouponYieldCurve& yield_curve_;
    SwaptionCurveRiskQuote quote_;
};

double normalized_value(
    long double numerator,
    double base_price,
    double bump)
{
    const long double h = static_cast<long double>(bump);

    const long double denominator =
        2.0L * static_cast<long double>(base_price) *
        h * h * h;

    if (!std::isfinite(numerator) ||
        !std::isfinite(denominator) || denominator <= 0.0L) {
        throw std::overflow_error(
            "Invalid cross-ultima finite-difference normalization");
    }

    const double value = static_cast<double>(numerator / denominator);

    if (!std::isfinite(value)) {
        throw std::overflow_error(
            "Non-finite normalized volatility-curve cross-ultima");
    }

    return value;
}

// Five-point central third derivative with the original
// curve-node bump h. The effective scalar-volatility bump is w*h.
double diagonal_ultima(
    const SupportedSwaptionPricer& pricer,
    double weight,
    double bump,
    double base_price)
{
    const double h = weight * bump;

    const double p2 = pricer.price(2.0 * h);
    const double p1 = pricer.price(h);
    const double m1 = pricer.price(-h);
    const double m2 = pricer.price(-2.0 * h);

    const long double numerator =
        static_cast<long double>(p2) -
        2.0L * static_cast<long double>(p1) +
        2.0L * static_cast<long double>(m1) -
        static_cast<long double>(m2);

    return normalized_value(numerator, base_price, bump);
}

// Six-point mixed stencil. Each node has its own effective
// scalar-volatility increment, determined by its interpolation weight.
double repeated_index_ultima(
    const SupportedSwaptionPricer& pricer,
    double repeated_weight,
    double distinct_weight,
    double bump,
    double base_price)
{
    const double a = repeated_weight * bump;
    const double b = distinct_weight * bump;

    const double pp = pricer.price(a + b);
    const double zp = pricer.price(b);
    const double mp = pricer.price(-a + b);

    const double pm = pricer.price(a - b);
    const double zm = pricer.price(-b);
    const double mm = pricer.price(-a - b);

    const long double numerator =
        static_cast<long double>(pp) -
        2.0L * static_cast<long double>(zp) +
        static_cast<long double>(mp) -
        static_cast<long double>(pm) +
        2.0L * static_cast<long double>(zm) -
        static_cast<long double>(mm);

    return normalized_value(numerator, base_price, bump);
}

void assign_symmetric(
    std::vector<std::vector<std::vector<double>>>& tensor,
    std::size_t i,
    std::size_t j,
    std::size_t k,
    double value)
{
    std::array<std::size_t, 3> indices{i, j, k};
    std::sort(indices.begin(), indices.end());

    do {
        tensor[indices[0]][indices[1]][indices[2]] = value;
    } while (std::next_permutation(
        indices.begin(), indices.end()));
}

} // namespace

SwaptionVolatilityCurveCrossUltimaSparseResult
swaption_volatility_curve_cross_ultima_sparse(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& volatility_curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionVolatilityCurveCrossUltimaOptions& options)
{
    const double bump = options.volatility_bump_size;

    if (!std::isfinite(bump) || bump <= 0.0) {
        throw std::invalid_argument(
            "Cross-ultima bump must be finite and positive");
    }

    const auto nodes = sorted_nodes(volatility_curve);

    for (const auto& node : nodes) {
        if (node.volatility <= 2.0 * bump) {
            throw std::invalid_argument(
                "Cross-ultima bump must be less than half of "
                "every curve-node volatility");
        }
    }

    const auto support =
        interpolation_support(nodes, quote.expiry);

    const double base_volatility =
        supported_volatility(volatility_curve, support);

    const SupportedSwaptionPricer pricer(
        yield_curve, quote, base_volatility);

    const double base_price = pricer.price();

    if (!std::isfinite(base_price) || base_price <= 0.0) {
        throw std::domain_error(
            "Cross-ultima requires a positive finite swaption price");
    }

    SwaptionVolatilityCurveCrossUltimaSparseResult result{};
    result.price = base_price;

    long double parallel_sum = 0.0L;

    // Only the one or two nodes in the interpolation support
    // can have non-zero third-order sensitivities.
    for (std::size_t a = 0; a < support.count; ++a) {
        const std::size_t i = support.indices[a];
        const double wi = support.weights[a];

        const double diagonal = diagonal_ultima(
            pricer, wi, bump, base_price);

        result.components.push_back({i, i, i, diagonal});

        parallel_sum += static_cast<long double>(diagonal);

        for (std::size_t b = a + 1; b < support.count; ++b) {
            const std::size_t j = support.indices[b];
            const double wj = support.weights[b];

            const double repeated_i = repeated_index_ultima(
                pricer, wi, wj, bump, base_price);

            const double repeated_j = repeated_index_ultima(
                pricer, wj, wi, bump, base_price);

            std::array<std::size_t, 3> indices_i{i, i, j};
            std::sort(indices_i.begin(), indices_i.end());

            result.components.push_back({
                indices_i[0], indices_i[1], indices_i[2], repeated_i
            });

            std::array<std::size_t, 3> indices_j{i, j, j};
            std::sort(indices_j.begin(), indices_j.end());

            result.components.push_back({
                indices_j[0], indices_j[1], indices_j[2], repeated_j
            });

            // Each repeated-index component has three unique
            // permutations in the full symmetric tensor.
            parallel_sum +=
                3.0L * static_cast<long double>(repeated_i);

            parallel_sum +=
                3.0L * static_cast<long double>(repeated_j);
        }
    }

    result.parallel_ultima = static_cast<double>(parallel_sum);

    if (!std::isfinite(result.parallel_ultima)) {
        throw std::overflow_error(
            "Non-finite parallel volatility-curve cross-ultima");
    }

    return result;
}

SwaptionVolatilityCurveCrossUltimaResult
swaption_volatility_curve_cross_ultima(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& volatility_curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionVolatilityCurveCrossUltimaOptions& options)
{
    const auto sparse = swaption_volatility_curve_cross_ultima_sparse(
        yield_curve, volatility_curve, quote, options);

    const std::size_t n = volatility_curve.volatilities.size();

    SwaptionVolatilityCurveCrossUltimaResult result{};
    result.price = sparse.price;
    result.parallel_ultima = sparse.parallel_ultima;

    result.cross_ultimas.assign(
        n, std::vector<std::vector<double>>(
            n, std::vector<double>(n, 0.0)));

    for (const auto& component : sparse.components) {
        assign_symmetric(
            result.cross_ultimas,
            component.i,
            component.j,
            component.k,
            component.value);
    }

    return result;
}

} // namespace quant
