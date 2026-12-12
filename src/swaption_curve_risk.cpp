#include "quant/swaption_curve_risk.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace quant {
namespace {

struct Node {
    double maturity;
    double rate;
};

std::vector<Node> sorted_nodes(const ZeroCouponYieldCurve& curve)
{
    if (curve.maturities.size() != curve.continuously_compounded_yields.size() ||
        curve.maturities.size() < 2) {
        throw std::invalid_argument("Curve requires at least two matching points");
    }

    std::vector<Node> nodes;
    for (std::size_t i = 0; i < curve.maturities.size(); ++i) {
        const double t = curve.maturities[i];
        const double r = curve.continuously_compounded_yields[i];
        if (!std::isfinite(t) || t <= 0.0 || !std::isfinite(r)) {
            throw std::invalid_argument("Invalid zero-coupon curve point");
        }
        nodes.push_back({t, r});
    }

    std::sort(nodes.begin(), nodes.end(),
              [](const Node& a, const Node& b) { return a.maturity < b.maturity; });

    for (std::size_t i = 1; i < nodes.size(); ++i) {
        if (nodes[i].maturity == nodes[i - 1].maturity) {
            throw std::invalid_argument("Curve maturities must be distinct");
        }
    }
    return nodes;
}

double zero_rate(const std::vector<Node>& nodes, double t)
{
    if (!std::isfinite(t) || t < 0.0) {
        throw std::invalid_argument("Maturity must be finite and non-negative");
    }
    if (t <= nodes.front().maturity) return nodes.front().rate;
    if (t >= nodes.back().maturity) return nodes.back().rate;

    const auto upper = std::upper_bound(
        nodes.begin(), nodes.end(), t,
        [](double value, const Node& node) { return value < node.maturity; });
    const auto lower = upper - 1;
    const double w = (t - lower->maturity) /
                     (upper->maturity - lower->maturity);
    return lower->rate + w * (upper->rate - lower->rate);
}

double cdf(double x)
{
    return 0.5 * std::erfc(-x / std::sqrt(2.0));
}

double pdf(double x)
{
    constexpr double inv_sqrt_2pi = 0.39894228040143267794;
    return inv_sqrt_2pi * std::exp(-0.5 * x * x);
}

void validate_quote(const SwaptionCurveRiskQuote& q)
{
    if (!std::isfinite(q.expiry) || q.expiry < 0.0 ||
        !std::isfinite(q.fixed_rate) ||
        !std::isfinite(q.notional) || q.notional <= 0.0 ||
        !std::isfinite(q.volatility) || q.volatility < 0.0) {
        throw std::invalid_argument("Invalid swaption quote");
    }
    if (q.payment_times.empty()) {
        throw std::invalid_argument("Payment schedule must not be empty");
    }

    double previous = q.expiry;
    for (double t : q.payment_times) {
        if (!std::isfinite(t) || t <= previous) {
            throw std::invalid_argument(
                "Payment times must be finite, increasing, and after expiry");
        }
        previous = t;
    }

    if (q.type != SwaptionType::Payer && q.type != SwaptionType::Receiver) {
        throw std::invalid_argument("Invalid swaption type");
    }
    if (q.volatility_type != SwaptionVolatilityType::Normal &&
        q.volatility_type != SwaptionVolatilityType::Lognormal) {
        throw std::invalid_argument("Invalid volatility type");
    }
    if (q.volatility_type == SwaptionVolatilityType::Lognormal &&
        q.fixed_rate <= 0.0) {
        throw std::invalid_argument("Black pricing requires a positive strike");
    }
}

double option_value(double forward, double strike, double expiry,
                    double volatility, SwaptionVolatilityType vol_type,
                    bool payer)
{
    const double sign = payer ? 1.0 : -1.0;
    const double intrinsic = std::max(sign * (forward - strike), 0.0);

    if (expiry == 0.0 || volatility == 0.0) return intrinsic;

    const double stdev = volatility * std::sqrt(expiry);

    if (vol_type == SwaptionVolatilityType::Normal) {
        const double d = (forward - strike) / stdev;
        return sign * (forward - strike) * cdf(sign * d) +
               stdev * pdf(d);
    }

    if (forward <= 0.0 || strike <= 0.0) {
        throw std::invalid_argument(
            "Black pricing requires positive forward and strike rates");
    }

    const double d1 = std::log(forward / strike) / stdev + 0.5 * stdev;
    const double d2 = d1 - stdev;
    return sign * (forward * cdf(sign * d1) - strike * cdf(sign * d2));
}

double price_unchecked(const ZeroCouponYieldCurve& curve,
                       const SwaptionCurveRiskQuote& q)
{
    const double p_expiry = discount_factor_from_curve(curve, q.expiry);
    double annuity = 0.0;
    double previous = q.expiry;
    double p_final = 0.0;

    for (double t : q.payment_times) {
        const double p = discount_factor_from_curve(curve, t);
        annuity += (t - previous) * p;
        previous = t;
        p_final = p;
    }

    if (!std::isfinite(annuity) || annuity <= 0.0) {
        throw std::domain_error("Swap annuity must be positive and finite");
    }

    const double forward = (p_expiry - p_final) / annuity;
    if (!std::isfinite(forward)) {
        throw std::domain_error("Forward swap rate is not finite");
    }

    const double value = option_value(
        forward, q.fixed_rate, q.expiry, q.volatility,
        q.volatility_type, q.type == SwaptionType::Payer);

    return q.notional * annuity * value;
}

double key_weight(const std::vector<Node>& nodes,
                  std::size_t index, double t)
{
    if (t <= nodes.front().maturity) return index == 0 ? 1.0 : 0.0;
    if (t >= nodes.back().maturity) {
        return index + 1 == nodes.size() ? 1.0 : 0.0;
    }

    const auto upper = std::upper_bound(
        nodes.begin(), nodes.end(), t,
        [](double value, const Node& node) { return value < node.maturity; });
    const std::size_t right = static_cast<std::size_t>(upper - nodes.begin());
    const std::size_t left = right - 1;
    const double w = (t - nodes[left].maturity) /
                     (nodes[right].maturity - nodes[left].maturity);

    if (index == left) return 1.0 - w;
    if (index == right) return w;
    return 0.0;
}

ZeroCouponYieldCurve bumped_curve(const ZeroCouponYieldCurve& curve,
                                  const std::vector<Node>& nodes,
                                  double bump, int key_index = -1)
{
    ZeroCouponYieldCurve bumped = curve;

    for (std::size_t i = 0; i < bumped.maturities.size(); ++i) {
        const double weight = key_index < 0
            ? 1.0
            : key_weight(nodes, static_cast<std::size_t>(key_index),
                         bumped.maturities[i]);

        bumped.continuously_compounded_yields[i] += bump * weight;
    }

    return bumped;
}

} // namespace

double discount_factor_from_curve(const ZeroCouponYieldCurve& curve,
                                  double maturity)
{
    const auto nodes = sorted_nodes(curve);
    return std::exp(-zero_rate(nodes, maturity) * maturity);
}

double price_swaption_from_curve(const ZeroCouponYieldCurve& curve,
                                 const SwaptionCurveRiskQuote& quote)
{
    (void)sorted_nodes(curve);
    validate_quote(quote);
    return price_unchecked(curve, quote);
}

SwaptionCurveRiskResult swaption_curve_risk(
    const ZeroCouponYieldCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionCurveRiskOptions& options)
{
    const auto nodes = sorted_nodes(curve);
    validate_quote(quote);

    if (!std::isfinite(options.bump_size) || options.bump_size <= 0.0) {
        throw std::invalid_argument("Risk bump must be finite and positive");
    }

    const double bump = options.bump_size;
    SwaptionCurveRiskResult result{};
    result.price = price_unchecked(curve, quote);

    const auto parallel_up = bumped_curve(curve, nodes, bump);
    const auto parallel_down = bumped_curve(curve, nodes, -bump);
    result.parallel_dv01 =
        (price_unchecked(parallel_up, quote) -
         price_unchecked(parallel_down, quote)) / 2.0;

    result.key_rate_dv01.resize(curve.maturities.size());

    for (std::size_t i = 0; i < curve.maturities.size(); ++i) {
        const double maturity = curve.maturities[i];

        const auto it = std::lower_bound(
            nodes.begin(), nodes.end(), maturity,
            [](const Node& node, double value) {
                return node.maturity < value;
            });

        const int sorted_index = static_cast<int>(it - nodes.begin());

        const auto up = bumped_curve(curve, nodes, bump, sorted_index);
        const auto down = bumped_curve(curve, nodes, -bump, sorted_index);

        result.key_rate_dv01[i] =
            (price_unchecked(up, quote) -
             price_unchecked(down, quote)) / 2.0;
    }

    return result;
}

} // namespace quant
