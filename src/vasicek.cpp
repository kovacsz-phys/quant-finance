#include "quant/vasicek.hpp"

#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>

namespace quant {
namespace {

void validate_parameters(const VasicekParameters& p)
{
    if (!std::isfinite(p.mean_reversion_rate) ||
        !std::isfinite(p.long_run_rate) ||
        !std::isfinite(p.volatility))
        throw std::invalid_argument("Vasicek parameters must be finite.");

    if (p.mean_reversion_rate <= 0.0)
        throw std::invalid_argument("Mean reversion rate must be positive.");

    if (p.volatility < 0.0)
        throw std::invalid_argument("Volatility cannot be negative.");
}

void validate_initial_rate(double rate)
{
    if (!std::isfinite(rate))
        throw std::invalid_argument("Initial rate must be finite.");
}

void validate_time(double time)
{
    if (!std::isfinite(time) || time < 0.0)
        throw std::invalid_argument("Time must be finite and non-negative.");
}

} // namespace

std::vector<VasicekPathPoint> simulate_vasicek_path(
    double initial_rate,
    double maturity,
    std::size_t steps,
    const VasicekParameters& parameters,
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
    const double decay = std::exp(-kappa * dt);

    const double variance_factor =
        -std::expm1(-2.0 * kappa * dt) / (2.0 * kappa);

    const double standard_deviation =
        parameters.volatility * std::sqrt(variance_factor);

    std::mt19937_64 generator(seed);
    std::normal_distribution<double> normal(0.0, 1.0);

    std::vector<VasicekPathPoint> path;
    path.reserve(steps + 1);

    double rate = initial_rate;
    path.push_back({0.0, rate});

    for (std::size_t i = 1; i <= steps; ++i)
    {
        const double z = normal(generator);

        rate = parameters.long_run_rate
            + (rate - parameters.long_run_rate) * decay
            + standard_deviation * z;

        if (!std::isfinite(rate))
            throw std::overflow_error("Vasicek simulation produced a non-finite rate.");

        const double time = (i == steps)
            ? maturity
            : static_cast<double>(i) * dt;

        path.push_back({time, rate});
    }

    return path;
}

double vasicek_expected_rate(
    double initial_rate,
    double time,
    const VasicekParameters& parameters)
{
    validate_initial_rate(initial_rate);
    validate_time(time);
    validate_parameters(parameters);

    const double decay =
        std::exp(-parameters.mean_reversion_rate * time);

    return parameters.long_run_rate
        + (initial_rate - parameters.long_run_rate) * decay;
}

double vasicek_rate_variance(
    double time,
    const VasicekParameters& parameters)
{
    validate_time(time);
    validate_parameters(parameters);

    const double kappa = parameters.mean_reversion_rate;

    return parameters.volatility * parameters.volatility
        * (-std::expm1(-2.0 * kappa * time))
        / (2.0 * kappa);
}

double vasicek_zero_coupon_bond_price(
    double initial_rate,
    double maturity,
    const VasicekParameters& parameters)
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

    const double B =
        -std::expm1(-kappa * maturity) / kappa;

    const double sigma_squared = sigma * sigma;

    const double log_A =
        (theta - sigma_squared / (2.0 * kappa * kappa))
            * (B - maturity)
        - sigma_squared * B * B / (4.0 * kappa);

    const double log_price = log_A - B * initial_rate;
    const double price = std::exp(log_price);

    if (!std::isfinite(price) || price <= 0.0)
        throw std::overflow_error("Invalid Vasicek bond price.");

    return price;
}

} // namespace quant
