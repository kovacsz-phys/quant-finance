#include "quant/swaption_volatility_curve_cross_ultima.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <utility>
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

double interpolate_volatility(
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
    const std::vector<std::pair<std::size_t, double>>& bumps)
{
    auto bumped = curve;

    for (const auto& [index, amount] : bumps) {
        bumped.volatilities[index] += amount;
    }

    return bumped;
}

double price_with_bumps(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    const std::vector<std::pair<std::size_t, double>>& bumps)
{
    return price_with_curve(
        yield_curve, bumped_curve(curve, bumps), quote);
}

double normalized_value(
    long double numerator,
    double base_price,
    double bump,
    double stencil_factor)
{
    const long double h = static_cast<long double>(bump);
    const long double denominator =
        static_cast<long double>(base_price) *
        static_cast<long double>(stencil_factor) *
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

// Five-point central third derivative for three identical indices.
double diagonal_ultima(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    std::size_t index,
    double bump,
    double base_price)
{
    const double p2 = price_with_bumps(
        yield_curve, curve, quote, {{index, 2.0 * bump}});
    const double p1 = price_with_bumps(
        yield_curve, curve, quote, {{index, bump}});
    const double m1 = price_with_bumps(
        yield_curve, curve, quote, {{index, -bump}});
    const double m2 = price_with_bumps(
        yield_curve, curve, quote, {{index, -2.0 * bump}});

    const long double numerator =
        static_cast<long double>(p2) -
        2.0L * static_cast<long double>(p1) +
        2.0L * static_cast<long double>(m1) -
        static_cast<long double>(m2);

    return normalized_value(
        numerator, base_price, bump, 2.0);
}

// Mixed third derivative with two identical indices.
// The second difference in the repeated index is differentiated
// centrally with respect to the remaining index.
double repeated_index_ultima(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    std::size_t repeated,
    std::size_t distinct,
    double bump,
    double base_price)
{
    const double pp = price_with_bumps(
        yield_curve, curve, quote,
        {{repeated, bump}, {distinct, bump}});
    const double zp = price_with_bumps(
        yield_curve, curve, quote, {{distinct, bump}});
    const double mp = price_with_bumps(
        yield_curve, curve, quote,
        {{repeated, -bump}, {distinct, bump}});

    const double pm = price_with_bumps(
        yield_curve, curve, quote,
        {{repeated, bump}, {distinct, -bump}});
    const double zm = price_with_bumps(
        yield_curve, curve, quote, {{distinct, -bump}});
    const double mm = price_with_bumps(
        yield_curve, curve, quote,
        {{repeated, -bump}, {distinct, -bump}});

    const long double numerator =
        static_cast<long double>(pp) -
        2.0L * static_cast<long double>(zp) +
        static_cast<long double>(mp) -
        static_cast<long double>(pm) +
        2.0L * static_cast<long double>(zm) -
        static_cast<long double>(mm);

    return normalized_value(
        numerator, base_price, bump, 2.0);
}

// Eight-corner central stencil for three distinct indices.
double distinct_index_ultima(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    std::size_t i,
    std::size_t j,
    std::size_t k,
    double bump,
    double base_price)
{
    long double numerator = 0.0L;

    for (int si : {-1, 1}) {
        for (int sj : {-1, 1}) {
            for (int sk : {-1, 1}) {
                const double price = price_with_bumps(
                    yield_curve, curve, quote,
                    {
                        {i, static_cast<double>(si) * bump},
                        {j, static_cast<double>(sj) * bump},
                        {k, static_cast<double>(sk) * bump}
                    });

                const int sign = si * sj * sk;
                numerator += static_cast<long double>(sign) *
                             static_cast<long double>(price);
            }
        }
    }

    return normalized_value(
        numerator, base_price, bump, 8.0);
}

void assign_symmetric(
    std::vector<std::vector<std::vector<double>>>& tensor,
    std::size_t i,
    std::size_t j,
    std::size_t k,
    double value)
{
    std::array<std::size_t, 3> indices{i, j, k};

    do {
        tensor[indices[0]][indices[1]][indices[2]] = value;
    } while (std::next_permutation(
        indices.begin(), indices.end()));
}


} // namespace

SwaptionVolatilityCurveCrossUltimaResult
swaption_volatility_curve_cross_ultima(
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

    const double base_price =
        price_with_curve(yield_curve, volatility_curve, quote);

    if (!std::isfinite(base_price) || base_price <= 0.0) {
        throw std::domain_error(
            "Cross-ultima requires a positive finite swaption price");
    }

    const std::size_t n = volatility_curve.volatilities.size();

    SwaptionVolatilityCurveCrossUltimaResult result{};
    result.price = base_price;
    result.cross_ultimas.assign(
        n, std::vector<std::vector<double>>(
            n, std::vector<double>(n, 0.0)));

    // Calculate each unique index combination and populate
    // all corresponding tensor permutations.
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = i; j < n; ++j) {
            for (std::size_t k = j; k < n; ++k) {
                double value = 0.0;

                if (i == k) {
                    value = diagonal_ultima(
                        yield_curve, volatility_curve, quote,
                        i, bump, base_price);
                } else if (i == j) {
                    value = repeated_index_ultima(
                        yield_curve, volatility_curve, quote,
                        i, k, bump, base_price);
                } else if (j == k) {
                    value = repeated_index_ultima(
                        yield_curve, volatility_curve, quote,
                        j, i, bump, base_price);
                } else {
                    value = distinct_index_ultima(
                        yield_curve, volatility_curve, quote,
                        i, j, k, bump, base_price);
                }

                assign_symmetric(
                    result.cross_ultimas, i, j, k, value);
            }
        }
    }

    long double parallel_sum = 0.0L;

    for (const auto& first_slice : result.cross_ultimas) {
        for (const auto& second_slice : first_slice) {
            for (double value : second_slice) {
                parallel_sum += static_cast<long double>(value);
            }
        }
    }

    result.parallel_ultima = static_cast<double>(parallel_sum);

    if (!std::isfinite(result.parallel_ultima)) {
        throw std::overflow_error(
            "Non-finite parallel volatility-curve cross-ultima");
    }


    return result;
}

} // namespace quant
