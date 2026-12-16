#include "quant/heston_analytical.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <stdexcept>

namespace quant {
namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double SQRT_TWO = 1.41421356237309504880;

using Complex = std::complex<double>;

void validate_inputs(
    double spot,
    double strike,
    double rate,
    double dividend_yield,
    double maturity,
    const HestonParameters& p,
    std::size_t integration_steps,
    double integration_upper)
{
    if (!std::isfinite(spot) ||
        !std::isfinite(strike) ||
        !std::isfinite(rate) ||
        !std::isfinite(dividend_yield) ||
        !std::isfinite(maturity) ||
        !std::isfinite(p.initial_variance) ||
        !std::isfinite(p.mean_reversion_rate) ||
        !std::isfinite(p.long_run_variance) ||
        !std::isfinite(p.volatility_of_variance) ||
        !std::isfinite(p.correlation) ||
        !std::isfinite(integration_upper)) {
        throw std::invalid_argument("All inputs must be finite.");
    }

    if (spot <= 0.0 || strike <= 0.0 || maturity <= 0.0) {
        throw std::invalid_argument(
            "Spot, strike, and maturity must be positive.");
    }

    if (p.initial_variance < 0.0 ||
        p.mean_reversion_rate <= 0.0 ||
        p.long_run_variance <= 0.0 ||
        p.volatility_of_variance < 0.0 ||
        p.correlation < -1.0 ||
        p.correlation > 1.0) {
        throw std::invalid_argument("Invalid Heston parameters.");
    }

    if (integration_steps < 2 || integration_steps % 2 != 0) {
        throw std::invalid_argument(
            "Integration steps must be a positive even integer.");
    }

    if (integration_upper <= 0.0) {
        throw std::invalid_argument(
            "Integration upper bound must be positive.");
    }
}

double normal_cdf(double x)
{
    return 0.5 * std::erfc(-x / SQRT_TWO);
}

// Exact integrated variance when volatility_of_variance is zero.
double deterministic_variance_call(
    double spot,
    double strike,
    double rate,
    double dividend_yield,
    double maturity,
    const HestonParameters& p)
{
    const double kappa = p.mean_reversion_rate;
    const double theta = p.long_run_variance;

    const double integrated_variance =
        theta * maturity +
        (p.initial_variance - theta) *
        (-std::expm1(-kappa * maturity)) / kappa;

    if (integrated_variance <= 0.0) {
        return std::max(
            spot * std::exp(-dividend_yield * maturity) -
            strike * std::exp(-rate * maturity),
            0.0);
    }

    const double standard_deviation = std::sqrt(integrated_variance);

    const double d1 =
        (std::log(spot / strike) +
         (rate - dividend_yield) * maturity +
         0.5 * integrated_variance) / standard_deviation;

    const double d2 = d1 - standard_deviation;

    return spot * std::exp(-dividend_yield * maturity) *
               normal_cdf(d1) -
           strike * std::exp(-rate * maturity) *
               normal_cdf(d2);
}

// Characteristic function of log(S_T).
Complex heston_characteristic_function(
    Complex u,
    double spot,
    double rate,
    double dividend_yield,
    double maturity,
    const HestonParameters& p)
{
    const Complex imaginary(0.0, 1.0);

    const double kappa = p.mean_reversion_rate;
    const double theta = p.long_run_variance;
    const double xi = p.volatility_of_variance;
    const double rho = p.correlation;

    const Complex iu = imaginary * u;
    const Complex b = kappa - rho * xi * iu;

    Complex d = std::sqrt(
        b * b + xi * xi * (iu + u * u));

    // Use the square-root branch with non-negative real part.
    if (d.real() < 0.0) {
        d = -d;
    }

    const Complex exp_minus_dT = std::exp(-d * maturity);

    Complex C;
    Complex D;

    // Select the algebraically equivalent representation that avoids
    // division by a small b+d or b-d.
    if (std::abs(b + d) >= std::abs(b - d)) {
        // Standard representation: |g| <= 1.
        const Complex g = (b - d) / (b + d);
        const Complex denominator = 1.0 - g * exp_minus_dT;

        D = ((b - d) / (xi * xi)) *
            (1.0 - exp_minus_dT) / denominator;

        const Complex logarithm =
            std::log(denominator / (1.0 - g));

        C =
            iu * (rate - dividend_yield) * maturity +
            (kappa * theta / (xi * xi)) *
            ((b - d) * maturity - 2.0 * logarithm);
    } else {
        // Reciprocal representation: |h| < 1.
        // This avoids the singularity when b+d approaches zero.
        const Complex h = (b + d) / (b - d);
        const Complex denominator = h - exp_minus_dT;

        D = ((b + d) / (xi * xi)) *
            (1.0 - exp_minus_dT) / denominator;

        const Complex logarithm =
            std::log(denominator / (h - 1.0));

        C =
            iu * (rate - dividend_yield) * maturity +
            (kappa * theta / (xi * xi)) *
            ((b - d) * maturity - 2.0 * logarithm);
    }

    return std::exp(
        C + D * p.initial_variance + iu * std::log(spot));
}

double heston_call_price(
    double spot,
    double strike,
    double rate,
    double dividend_yield,
    double maturity,
    const HestonParameters& p,
    std::size_t integration_steps,
    double integration_upper)
{
    validate_inputs(
        spot, strike, rate, dividend_yield, maturity,
        p, integration_steps, integration_upper);

    if (p.volatility_of_variance == 0.0) {
        return deterministic_variance_call(
            spot, strike, rate, dividend_yield, maturity, p);
    }

    const Complex imaginary(0.0, 1.0);
    const double log_strike = std::log(strike);

    // Exact risk-neutral first moment:
    // phi(-i) = E[S_T] = S_0 * exp((r-q)T).
    // Evaluating the general characteristic-function representation
    // at exactly -i can introduce an artificial 0/0 singularity.
    const double phi_minus_i =
        spot * std::exp((rate - dividend_yield) * maturity);

    if (!std::isfinite(phi_minus_i) || phi_minus_i <= 0.0) {
        throw std::runtime_error(
            "Invalid Heston characteristic function normalization.");
    }

    const double h =
        integration_upper / static_cast<double>(integration_steps);

    auto integrand = [&](double u, bool first_probability) {
        const Complex argument =
            first_probability
                ? Complex(u, -1.0)
                : Complex(u, 0.0);

        const Complex phi =
            heston_characteristic_function(
                argument, spot, rate, dividend_yield, maturity, p);

        const Complex phase =
            std::exp(-imaginary * u * log_strike);

        Complex value = phase * phi / (imaginary * u);

        if (first_probability) {
            value /= phi_minus_i;
        }

        return value.real();
    };

    // Simpson integration. The integrands have finite limits at zero;
    // evaluating at a very small positive value approximates those limits.
    const double epsilon = 1.0e-8;

    auto integrate_probability = [&](bool first_probability) {
        double sum =
            integrand(epsilon, first_probability) +
            integrand(integration_upper, first_probability);

        for (std::size_t j = 1; j < integration_steps; ++j) {
            const double u = j * h;

            const double weight = (j % 2 == 0) ? 2.0 : 4.0;

            sum += weight * integrand(u, first_probability);
        }

        return (h / 3.0) * sum / PI;
    };

    const double probability_1 =
        0.5 + integrate_probability(true);

    const double probability_2 =
        0.5 + integrate_probability(false);

    const double call =
        spot * std::exp(-dividend_yield * maturity) * probability_1 -
        strike * std::exp(-rate * maturity) * probability_2;

    if (!std::isfinite(call)) {
        throw std::runtime_error(
            "Heston analytical pricing produced a non-finite result.");
    }

    return std::max(call, 0.0);
}

} // namespace

double heston_european_call(
    double spot,
    double strike,
    double rate,
    double dividend_yield,
    double maturity,
    const HestonParameters& parameters,
    std::size_t integration_steps,
    double integration_upper)
{
    return heston_call_price(
        spot, strike, rate, dividend_yield, maturity,
        parameters, integration_steps, integration_upper);
}

double heston_european_put(
    double spot,
    double strike,
    double rate,
    double dividend_yield,
    double maturity,
    const HestonParameters& parameters,
    std::size_t integration_steps,
    double integration_upper)
{
    const double call = heston_call_price(
        spot, strike, rate, dividend_yield, maturity,
        parameters, integration_steps, integration_upper);

    // European put-call parity.
    return call -
           spot * std::exp(-dividend_yield * maturity) +
           strike * std::exp(-rate * maturity);
}

} // namespace quant