#include "quant/swaption_volatility_vomma.hpp"

#include <cmath>
#include <stdexcept>

namespace quant {

SwaptionVolatilityVommaResult swaption_volatility_vomma(
    const ZeroCouponYieldCurve& curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionVolatilityVommaOptions& options)
{
    const double bump = options.volatility_bump_size;

    if (!std::isfinite(bump) || bump <= 0.0) {
        throw std::invalid_argument(
            "Swaption vomma volatility bump must be finite and positive");
    }

    if (!std::isfinite(quote.volatility) ||
        quote.volatility <= bump) {
        throw std::invalid_argument(
            "Swaption vomma volatility bump must be smaller than "
            "the quoted volatility");
    }

    const double price = price_swaption_from_curve(curve, quote);

    if (!std::isfinite(price) || price <= 0.0) {
        throw std::domain_error(
            "Swaption vomma requires a positive finite swaption price");
    }

    auto vol_up_quote = quote;
    auto vol_down_quote = quote;

    vol_up_quote.volatility += bump;
    vol_down_quote.volatility -= bump;

    const double price_up =
        price_swaption_from_curve(curve, vol_up_quote);
    const double price_down =
        price_swaption_from_curve(curve, vol_down_quote);

    const double numerator = price_up - 2.0 * price + price_down;

    if (!std::isfinite(numerator)) {
        throw std::overflow_error(
            "Non-finite swaption vomma finite-difference numerator");
    }

    const double denominator = price * bump * bump;

    if (!std::isfinite(denominator) || denominator <= 0.0) {
        throw std::overflow_error(
            "Invalid swaption vomma normalization");
    }

    const double normalized_vomma = numerator / denominator;

    if (!std::isfinite(normalized_vomma)) {
        throw std::overflow_error(
            "Non-finite normalized swaption vomma");
    }

    return {price, normalized_vomma};
}

} // namespace quant
