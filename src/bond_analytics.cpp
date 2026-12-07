#include "quant/bond_analytics.hpp"

#include <cmath>
#include <stdexcept>

namespace quant {
namespace {

void validate_maturity(double maturity)
{
    if (!std::isfinite(maturity) || maturity < 0.0) {
        throw std::invalid_argument(
            "Maturity must be finite and non-negative."
        );
    }
}

void validate_bond_price(double price)
{
    if (!std::isfinite(price) || price <= 0.0) {
        throw std::invalid_argument(
            "Bond price must be finite and positive."
        );
    }
}

double log_bond_price(
    double maturity,
    const ZeroCouponBondPricer& bond_pricer
)
{
    const double price = bond_pricer(maturity);
    validate_bond_price(price);
    return std::log(price);
}

} // namespace

double zero_coupon_yield(
    double maturity,
    double bond_price
)
{
    validate_maturity(maturity);
    validate_bond_price(bond_price);

    if (maturity == 0.0) {
        throw std::invalid_argument(
            "Zero-coupon yield is undefined at zero maturity."
        );
    }

    return -std::log(bond_price) / maturity;
}

double forward_rate(
    double start_maturity,
    double end_maturity,
    double start_bond_price,
    double end_bond_price
)
{
    validate_maturity(start_maturity);
    validate_maturity(end_maturity);
    validate_bond_price(start_bond_price);
    validate_bond_price(end_bond_price);

    if (end_maturity <= start_maturity) {
        throw std::invalid_argument(
            "End maturity must be greater than start maturity."
        );
    }

    return -std::log(end_bond_price / start_bond_price)
        / (end_maturity - start_maturity);
}

double instantaneous_forward_rate(
    double maturity,
    const ZeroCouponBondPricer& bond_pricer,
    double finite_difference_step
)
{
    validate_maturity(maturity);

    if (!bond_pricer) {
        throw std::invalid_argument(
            "Bond pricer callback must not be empty."
        );
    }

    if (!std::isfinite(finite_difference_step)
        || finite_difference_step <= 0.0) {
        throw std::invalid_argument(
            "Finite-difference step must be finite and positive."
        );
    }

    const double h = finite_difference_step;

    if (!std::isfinite(maturity + 2.0 * h)) {
        throw std::invalid_argument(
            "Maturity and finite-difference step are too large."
        );
    }

    double derivative;

    if (maturity >= h) {
        // Central difference:
        // g'(T) ~= [g(T+h) - g(T-h)] / (2h).
        const double g_plus = log_bond_price(
            maturity + h, bond_pricer
        );
        const double g_minus = log_bond_price(
            maturity - h, bond_pricer
        );

        derivative = (g_plus - g_minus) / (2.0 * h);
    } else {
        // Second-order forward difference:
        // g'(T) ~= [-3g(T) + 4g(T+h) - g(T+2h)] / (2h).
        const double g_0 = log_bond_price(maturity, bond_pricer);
        const double g_plus = log_bond_price(
            maturity + h, bond_pricer
        );
        const double g_plus_2 = log_bond_price(
            maturity + 2.0 * h, bond_pricer
        );

        derivative = (
            -3.0 * g_0 + 4.0 * g_plus - g_plus_2
        ) / (2.0 * h);
    }

    const double result = -derivative;

    if (!std::isfinite(result)) {
        throw std::runtime_error(
            "Instantaneous forward rate calculation failed."
        );
    }

    return result;
}

} // namespace quant
