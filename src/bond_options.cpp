#include "quant/bond_options.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace quant {
namespace {

double normal_cdf(double x)
{
    return 0.5 * std::erfc(-x / std::sqrt(2.0));
}

double vasicek_bond_option_price(
    double initial_rate,
    double option_expiry,
    double bond_maturity,
    double strike,
    const VasicekParameters& parameters,
    bool is_call)
{
    if (!std::isfinite(option_expiry) || option_expiry < 0.0 ||
        !std::isfinite(bond_maturity) ||
        bond_maturity <= option_expiry) {
        throw std::invalid_argument(
            "Invalid bond option expiry or maturity");
    }

    if (!std::isfinite(strike) || strike <= 0.0) {
        throw std::invalid_argument(
            "Bond option strike must be finite and positive");
    }

    const double discount_expiry =
        vasicek_zero_coupon_bond_price(
            initial_rate, option_expiry, parameters);

    const double discount_maturity =
        vasicek_zero_coupon_bond_price(
            initial_rate, bond_maturity, parameters);

    const double kappa = parameters.mean_reversion_rate;
    const double sigma = parameters.volatility;

    const double bond_loading =
        -std::expm1(-kappa * (bond_maturity - option_expiry))
        / kappa;

    const double rate_variance_factor =
        -std::expm1(-2.0 * kappa * option_expiry)
        / (2.0 * kappa);

    const double bond_price_volatility =
        sigma * bond_loading * std::sqrt(rate_variance_factor);

    // Deterministic limit: no uncertainty in the bond price at expiry.
    if (bond_price_volatility == 0.0) {
        const double discounted_intrinsic =
            discount_maturity - strike * discount_expiry;

        return is_call
            ? std::max(0.0, discounted_intrinsic)
            : std::max(0.0, -discounted_intrinsic);
    }

    const double log_moneyness =
        std::log(discount_maturity)
        - std::log(strike)
        - std::log(discount_expiry);

    const double d1 =
        log_moneyness / bond_price_volatility
        + 0.5 * bond_price_volatility;

    const double d2 = d1 - bond_price_volatility;

    const double price = is_call
        ? discount_maturity * normal_cdf(d1)
            - strike * discount_expiry * normal_cdf(d2)
        : strike * discount_expiry * normal_cdf(-d2)
            - discount_maturity * normal_cdf(-d1);

    return std::max(0.0, price);
}

} // namespace

double vasicek_zero_coupon_bond_call_price(
    double initial_rate,
    double option_expiry,
    double bond_maturity,
    double strike,
    const VasicekParameters& parameters)
{
    return vasicek_bond_option_price(
        initial_rate, option_expiry, bond_maturity,
        strike, parameters, true);
}

double vasicek_zero_coupon_bond_put_price(
    double initial_rate,
    double option_expiry,
    double bond_maturity,
    double strike,
    const VasicekParameters& parameters)
{
    return vasicek_bond_option_price(
        initial_rate, option_expiry, bond_maturity,
        strike, parameters, false);
}

} // namespace quant
