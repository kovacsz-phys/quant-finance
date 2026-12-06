#include "quant/cir.hpp"

#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>

namespace quant {
namespace {

void validate_parameters(const CIRParameters& p)
{
    if (!std::isfinite(p.mean_reversion_rate) ||
        !std::isfinite(p.long_run_rate) ||
        !std::isfinite(p.volatility))
    {
        throw std::invalid_argument("CIR parameters must be finite.");
    }

    if (p.mean_reversion_rate <= 0.0)
        throw std::invalid_argument("Mean reversion rate must be positive.");

    if (p.long_run_rate <= 0.0)
        throw std::invalid_argument("Long-run rate must be positive.");

    if (p.volatility < 0.0)
        throw std::invalid_argument("Volatility cannot be negative.");
}

void validate_initial_rate(double rate)
{
    if (!std::isfinite(rate) || rate < 0.0)
        throw std::invalid_argument("Initial rate must be finite and non-negative.");
}

void validate_time(double time)
{
    if (!std::isfinite(time) || time < 0.0)
        throw std::invalid_argument("Time must be finite and non-negative.");
}

double sample_noncentral_chi_squared(
    double degrees_of_freedom,
    double noncentrality,
    std::mt19937_64& generator)
{
    if (!std::isfinite(degrees_of_freedom) ||
        degrees_of_freedom <= 0.0 ||
        !std::isfinite(noncentrality) ||
        noncentrality < 0.0)
    {
        throw std::overflow_error("Invalid noncentral chi-squared parameters.");
    }

    const double poisson_mean = 0.5 * noncentrality;

    // Avoid exceeding the representable range of the Poisson sampler.
    if (!std::isfinite(poisson_mean) ||
        poisson_mean > 1.0e12)
    {
        throw std::overflow_error(
            "Noncentrality is too large for reliable sampling.");
    }

    std::poisson_distribution<unsigned long long> poisson(poisson_mean);
    const unsigned long long count = poisson(generator);

    const double shape =
        0.5 * degrees_of_freedom + static_cast<double>(count);

    std::gamma_distribution<double> gamma(shape, 2.0);
    const double sample = gamma(generator);

    if (!std::isfinite(sample) || sample < 0.0)
        throw std::overflow_error("Noncentral chi-squared sampling failed.");

    return sample;
}

double log_expm1_positive(double x)
{
    if (x <= 0.0)
        throw std::invalid_argument("Argument must be positive.");

    if (x > 0.6931471805599453)
        return x + std::log1p(-std::exp(-x));

    return std::log(std::expm1(x));
}

} // namespace

std::vector<CIRPathPoint> simulate_cir_path(
    double initial_rate,
    double maturity,
    std::size_t steps,
    const CIRParameters& parameters,
    std::uint64_t seed)
{
    validate_initial_rate(initial_rate);
    validate_parameters(parameters);

    if (!std::isfinite(maturity) || maturity <= 0.0)
        throw std::invalid_argument("Maturity must be finite and positive.");

    if (steps == 0)
        throw std::invalid_argument("Number of steps must be positive.");

    const double dt = maturity / static_cast<double>(steps);
    const double kappa = parameters.mean_reversion_rate;
    const double theta = parameters.long_run_rate;
    const double sigma = parameters.volatility;

    const double decay = std::exp(-kappa * dt);

    std::mt19937_64 generator(seed);

    std::vector<CIRPathPoint> path;
    path.reserve(steps + 1);

    double rate = initial_rate;
    path.push_back({0.0, rate});

    if (sigma == 0.0)
    {
        for (std::size_t i = 1; i <= steps; ++i)
        {
            rate = theta + (rate - theta) * decay;

            const double time = (i == steps)
                ? maturity
                : static_cast<double>(i) * dt;

            path.push_back({time, rate});
        }

        return path;
    }

    const double one_minus_decay = -std::expm1(-kappa * dt);
    const double sigma_squared = sigma * sigma;

    const double scale =
        sigma_squared * one_minus_decay / (4.0 * kappa);

    const double degrees_of_freedom =
        4.0 * kappa * theta / sigma_squared;

    for (std::size_t i = 1; i <= steps; ++i)
    {
        const double noncentrality =
            4.0 * kappa * decay * rate /
            (sigma_squared * one_minus_decay);

        const double chi_squared = sample_noncentral_chi_squared(
            degrees_of_freedom,
            noncentrality,
            generator);

        rate = scale * chi_squared;

        if (!std::isfinite(rate) || rate < 0.0)
            throw std::overflow_error("CIR simulation produced an invalid rate.");

        const double time = (i == steps)
            ? maturity
            : static_cast<double>(i) * dt;

        path.push_back({time, rate});
    }

    return path;
}

double cir_expected_rate(
    double initial_rate,
    double time,
    const CIRParameters& parameters)
{
    validate_initial_rate(initial_rate);
    validate_time(time);
    validate_parameters(parameters);

    const double decay =
        std::exp(-parameters.mean_reversion_rate * time);

    return parameters.long_run_rate
        + (initial_rate - parameters.long_run_rate) * decay;
}

double cir_rate_variance(
    double initial_rate,
    double time,
    const CIRParameters& parameters)
{
    validate_initial_rate(initial_rate);
    validate_time(time);
    validate_parameters(parameters);

    const double kappa = parameters.mean_reversion_rate;
    const double sigma = parameters.volatility;
    const double decay = std::exp(-kappa * time);
    const double one_minus_decay = -std::expm1(-kappa * time);

    return initial_rate * sigma * sigma * decay
            * one_minus_decay / kappa
        + parameters.long_run_rate * sigma * sigma
            * one_minus_decay * one_minus_decay / (2.0 * kappa);
}

double cir_zero_coupon_bond_price(
    double initial_rate,
    double maturity,
    const CIRParameters& parameters)
{
    validate_initial_rate(initial_rate);
    validate_parameters(parameters);

    if (!std::isfinite(maturity) || maturity < 0.0)
        throw std::invalid_argument("Maturity must be finite and non-negative.");

    if (maturity == 0.0)
        return 1.0;

    const double kappa = parameters.mean_reversion_rate;
    const double theta = parameters.long_run_rate;
    const double sigma = parameters.volatility;

    // With zero volatility, the short-rate path is deterministic.
    if (sigma == 0.0)
    {
        const double B = -std::expm1(-kappa * maturity) / kappa;

        const double log_price =
            -theta * maturity - (initial_rate - theta) * B;

        const double price = std::exp(log_price);

        if (!std::isfinite(price) || price <= 0.0)
            throw std::overflow_error("Invalid CIR bond price.");

        return price;
    }

    const double gamma =
        std::sqrt(kappa * kappa + 2.0 * sigma * sigma);

    const double x = gamma * maturity;

    const double ratio =
        2.0 * gamma * std::exp(-x) / (-std::expm1(-x));

    const double B = 2.0 / (gamma + kappa + ratio);

    const double log_denominator =
        log_expm1_positive(x)
        + std::log(gamma + kappa + ratio);

    const double log_A =
        (2.0 * kappa * theta / (sigma * sigma))
        * (std::log(2.0 * gamma)
           + 0.5 * (kappa + gamma) * maturity
           - log_denominator);

    const double log_price = log_A - B * initial_rate;
    const double price = std::exp(log_price);

    if (!std::isfinite(price) || price <= 0.0)
        throw std::overflow_error("Invalid CIR bond price.");

    return price;
}

bool cir_satisfies_feller_condition(const CIRParameters& parameters)
{
    validate_parameters(parameters);

    return 2.0 * parameters.mean_reversion_rate
            * parameters.long_run_rate
        >= parameters.volatility * parameters.volatility;
}

} // namespace quant
