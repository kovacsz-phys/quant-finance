#include "quant/sabr.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <stdexcept>

namespace quant {

std::vector<SABRPathPoint> simulate_sabr_path(
    double initial_forward,
    double maturity,
    std::size_t steps,
    const SABRParameters& parameters,
    std::uint64_t seed)
{
    const double alpha = parameters.alpha;
    const double beta = parameters.beta;
    const double rho = parameters.rho;
    const double nu = parameters.nu;

    if (!std::isfinite(initial_forward) ||
        !std::isfinite(maturity) ||
        !std::isfinite(alpha) ||
        !std::isfinite(beta) ||
        !std::isfinite(rho) ||
        !std::isfinite(nu))
    {
        throw std::invalid_argument(
            "SABR inputs must be finite.");
    }

    if (maturity <= 0.0)
    {
        throw std::invalid_argument(
            "Maturity must be positive.");
    }

    if (steps == 0)
    {
        throw std::invalid_argument(
            "Number of steps must be positive.");
    }

    if (alpha <= 0.0)
    {
        throw std::invalid_argument(
            "Initial volatility alpha must be positive.");
    }

    if (beta < 0.0 || beta > 1.0)
    {
        throw std::invalid_argument(
            "Beta must be between zero and one.");
    }

    if (rho < -1.0 || rho > 1.0)
    {
        throw std::invalid_argument(
            "Correlation rho must be between -1 and 1.");
    }

    if (nu < 0.0)
    {
        throw std::invalid_argument(
            "Volatility of volatility nu cannot be negative.");
    }

    if (beta > 0.0 && initial_forward <= 0.0)
    {
        throw std::invalid_argument(
            "Initial forward must be positive when beta is greater than zero.");
    }

    const double dt = maturity / static_cast<double>(steps);
    const double sqrt_dt = std::sqrt(dt);
    const double orthogonal_weight = std::sqrt(1.0 - rho * rho);

    std::mt19937_64 generator(seed);
    std::normal_distribution<double> normal(0.0, 1.0);

    std::vector<SABRPathPoint> path;
    path.reserve(steps + 1);

    double forward = initial_forward;
    double volatility = alpha;

    path.push_back({0.0, forward, volatility});

    for (std::size_t i = 0; i < steps; ++i)
    {
        const double z_forward = normal(generator);
        const double z_independent = normal(generator);

        const double z_volatility =
            rho * z_forward + orthogonal_weight * z_independent;

        if (beta == 1.0)
        {
            // Log-Euler update preserves positive forward values.
            forward *= std::exp(
                -0.5 * volatility * volatility * dt
                + volatility * sqrt_dt * z_forward);
        }
        else
        {
            // Euler update for normal and CEV-type SABR dynamics.
            const double diffusion =
                volatility * std::pow(std::abs(forward), beta);

            forward += diffusion * sqrt_dt * z_forward;

            // For beta > 0, project negative values onto zero.
            // For beta == 0, negative forwards are allowed.
            if (beta > 0.0)
            {
                forward = std::max(forward, 0.0);
            }
        }

        // Exact lognormal update for the volatility process.
        volatility *= std::exp(
            -0.5 * nu * nu * dt
            + nu * sqrt_dt * z_volatility);

        if (!std::isfinite(forward) ||
            !std::isfinite(volatility) ||
            volatility <= 0.0)
        {
            throw std::overflow_error(
                "SABR simulation produced an invalid state.");
        }

        const double time =
            static_cast<double>(i + 1) * dt;

        path.push_back({time, forward, volatility});
    }

    return path;
}

} // namespace quant
