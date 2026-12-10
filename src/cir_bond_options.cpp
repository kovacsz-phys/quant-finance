#include "quant/bond_options.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace quant {
namespace {

constexpr double EPS = 1.0e-14;
constexpr double FPMIN = 1.0e-300;

double regularized_gamma_p(double a, double x)
{
    if (!std::isfinite(a) || a <= 0.0 ||
        !std::isfinite(x) || x < 0.0) {
        throw std::invalid_argument("Invalid regularized gamma arguments.");
    }

    if (x == 0.0)
        return 0.0;

    const double log_factor =
        -x + a * std::log(x) - std::lgamma(a);

    if (x < a + 1.0) {
        double term = 1.0 / a;
        double sum = term;
        double ap = a;

        for (int n = 1; n <= 100000; ++n) {
            ap += 1.0;
            term *= x / ap;
            sum += term;

            if (std::abs(term) <= std::abs(sum) * EPS)
                return std::clamp(sum * std::exp(log_factor), 0.0, 1.0);
        }

        throw std::runtime_error("Regularized gamma series did not converge.");
    }

    double b = x + 1.0 - a;
    double c = 1.0 / FPMIN;
    double d = 1.0 / std::max(std::abs(b), FPMIN);

    if (b < 0.0)
        d = -d;

    double h = d;

    for (int i = 1; i <= 100000; ++i) {
        const double an = -static_cast<double>(i)
                          * (static_cast<double>(i) - a);

        b += 2.0;
        d = an * d + b;

        if (std::abs(d) < FPMIN)
            d = FPMIN;

        c = b + an / c;

        if (std::abs(c) < FPMIN)
            c = FPMIN;

        d = 1.0 / d;
        const double delta = d * c;
        h *= delta;

        if (std::abs(delta - 1.0) < EPS) {
            const double q = std::exp(log_factor) * h;
            return std::clamp(1.0 - q, 0.0, 1.0);
        }
    }

    throw std::runtime_error("Regularized gamma continued fraction did not converge.");
}

double noncentral_chi_squared_cdf(
    double x, double degrees_of_freedom, double noncentrality)
{
    if (!std::isfinite(x) ||
        !std::isfinite(degrees_of_freedom) ||
        degrees_of_freedom <= 0.0 ||
        !std::isfinite(noncentrality) ||
        noncentrality < 0.0) {
        throw std::invalid_argument("Invalid noncentral chi-squared arguments.");
    }

    if (x <= 0.0)
        return 0.0;

    const double mu = 0.5 * noncentrality;

    if (mu == 0.0)
        return regularized_gamma_p(0.5 * degrees_of_freedom, 0.5 * x);

    if (mu > 1.0e7)
        throw std::overflow_error(
            "Noncentrality is too large for reliable CDF evaluation.");

    const auto poisson_weight = [mu](unsigned long long k) {
        return std::exp(
            -mu + static_cast<double>(k) * std::log(mu)
            - std::lgamma(static_cast<double>(k) + 1.0));
    };

    const auto gamma_cdf = [=](unsigned long long k) {
        return regularized_gamma_p(
            0.5 * degrees_of_freedom + static_cast<double>(k),
            0.5 * x);
    };

    const auto mode = static_cast<unsigned long long>(std::floor(mu));
    const double mode_weight = poisson_weight(mode);

    double result = mode_weight * gamma_cdf(mode);
    double total_weight = mode_weight;

    // Sum the upper Poisson tail.
    double weight = mode_weight;
    unsigned long long k = mode;

    for (int n = 0; n < 1000000; ++n) {
        ++k;
        weight *= mu / static_cast<double>(k);

        result += weight * gamma_cdf(k);
        total_weight += weight;

        const double next_ratio = mu / static_cast<double>(k + 1);

        if (next_ratio < 1.0) {
            const double remaining =
                weight * next_ratio / (1.0 - next_ratio);

            if (remaining < EPS * total_weight)
                break;
        }

        if (n == 999999)
            throw std::runtime_error("Upper Poisson mixture did not converge.");
    }

       // Sum the lower Poisson tail.
    weight = mode_weight;
    k = mode;

    for (int n = 0; k > 0 && n < 1000000; ++n) {
        weight *= static_cast<double>(k) / mu;
        --k;

        result += weight * gamma_cdf(k);
        total_weight += weight;

        if (k == 0)
            break;

        const double next_ratio = static_cast<double>(k) / mu;

        if (next_ratio < 1.0) {
            const double remaining =
                weight * next_ratio / (1.0 - next_ratio);

            if (remaining < EPS * total_weight)
                break;
        }

        if (n == 999999)
            throw std::runtime_error(
                "Lower Poisson mixture did not converge.");
    }

    // Verify that the Poisson mixture accounts for essentially
    // the entire probability mass.
    if (!std::isfinite(total_weight) ||
        std::abs(total_weight - 1.0) > 1.0e-10) {
        throw std::runtime_error(
            "Poisson mixture probability weights do not sum to one.");
    }

    return std::clamp(result, 0.0, 1.0);
}  

double cir_bond_option_price(
    double initial_rate,
    double option_expiry,
    double bond_maturity,
    double strike,
    const CIRParameters& parameters)
{
    if (!std::isfinite(option_expiry) || option_expiry < 0.0 ||
        !std::isfinite(bond_maturity) ||
        bond_maturity <= option_expiry) {
        throw std::invalid_argument("Invalid bond option expiry or maturity.");
    }

    if (!std::isfinite(strike) || strike <= 0.0)
        throw std::invalid_argument("Strike must be finite and positive.");

    const double p_expiry = cir_zero_coupon_bond_price(
        initial_rate, option_expiry, parameters);

    const double p_maturity = cir_zero_coupon_bond_price(
        initial_rate, bond_maturity, parameters);

    const double sigma = parameters.volatility;

    // Deterministic limit.
    if (sigma == 0.0 || option_expiry == 0.0)
        return std::max(0.0, p_maturity - strike * p_expiry);

    const double kappa = parameters.mean_reversion_rate;
    const double theta = parameters.long_run_rate;
    const double sigma2 = sigma * sigma;

    const double remaining = bond_maturity - option_expiry;

    const double a = cir_zero_coupon_bond_price(
        0.0, remaining, parameters);

    const double b = std::log(a) -
        std::log(cir_zero_coupon_bond_price(1.0, remaining, parameters));

    const double critical_rate = std::log(a / strike) / b;

    // A CIR bond price cannot exceed A when the short rate is non-negative.
    if (critical_rate <= 0.0)
        return 0.0;

    const double gamma =
        std::sqrt(kappa * kappa + 2.0 * sigma2);

    const double exp_negative =
        std::exp(-gamma * option_expiry);

    const double one_minus_exp =
        -std::expm1(-gamma * option_expiry);

    const double phi =
        2.0 * gamma * exp_negative /
        (sigma2 * one_minus_exp);

    const double psi = (kappa + gamma) / sigma2;

    const double degrees_of_freedom =
        4.0 * kappa * theta / sigma2;

    const double phi_squared_exp =
        (4.0 * gamma * gamma / (sigma2 * sigma2))
        * exp_negative / (one_minus_exp * one_minus_exp);

    const double x1 =
        2.0 * critical_rate * (phi + psi + b);

    const double x2 =
        2.0 * critical_rate * (phi + psi);

    const double lambda1 =
        2.0 * phi_squared_exp * initial_rate /
        (phi + psi + b);

    const double lambda2 =
        2.0 * phi_squared_exp * initial_rate /
        (phi + psi);

    const double cdf1 = noncentral_chi_squared_cdf(
        x1, degrees_of_freedom, lambda1);

    const double cdf2 = noncentral_chi_squared_cdf(
        x2, degrees_of_freedom, lambda2);

    const double call =
        p_maturity * cdf1 - strike * p_expiry * cdf2;

    return std::max(0.0, call);
}

} // namespace

double cir_zero_coupon_bond_call_price(
    double initial_rate,
    double option_expiry,
    double bond_maturity,
    double strike,
    const CIRParameters& parameters)
{
    return cir_bond_option_price(
        initial_rate, option_expiry, bond_maturity,
        strike, parameters);
}

double cir_zero_coupon_bond_put_price(
    double initial_rate,
    double option_expiry,
    double bond_maturity,
    double strike,
    const CIRParameters& parameters)
{
    const double call = cir_bond_option_price(
        initial_rate, option_expiry, bond_maturity,
        strike, parameters);

    const double p_expiry = cir_zero_coupon_bond_price(
        initial_rate, option_expiry, parameters);

    const double p_maturity = cir_zero_coupon_bond_price(
        initial_rate, bond_maturity, parameters);

    return std::max(0.0, call + strike * p_expiry - p_maturity);
}

} // namespace quant
