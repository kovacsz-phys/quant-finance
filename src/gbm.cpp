#include "quant/gbm.hpp"

#include <cmath>
#include <random>
#include <stdexcept>

namespace quant {

std::vector<double> simulate_gbm_path(
    double spot,
    double rate,
    double volatility,
    double maturity,
    std::size_t steps,
    std::uint64_t seed)
{
    if (!std::isfinite(spot) ||
        !std::isfinite(rate) ||
        !std::isfinite(volatility) ||
        !std::isfinite(maturity))
    {
        throw std::invalid_argument(
            "All input parameters must be finite.");
    }

    if (spot <= 0.0)
    {
        throw std::invalid_argument(
            "Spot price must be positive.");
    }

    if (volatility <= 0.0)
    {
        throw std::invalid_argument(
            "Volatility must be positive.");
    }

    if (maturity <= 0.0)
    {
        throw std::invalid_argument(
            "Maturity must be positive.");
    }

    if (steps == 0)
    {
        throw std::invalid_argument(
            "Number of time steps must be positive.");
    }

    const double dt =
        maturity / static_cast<double>(steps);

    const double drift =
        (rate - 0.5 * volatility * volatility) * dt;

    const double diffusion =
        volatility * std::sqrt(dt);

    std::mt19937_64 generator(seed);
    std::normal_distribution<double> normal(0.0, 1.0);

    std::vector<double> path;
    path.reserve(steps + 1);

    path.push_back(spot);

    for (std::size_t i = 0; i < steps; ++i)
    {
        const double z = normal(generator);

        const double exponent =
            drift + diffusion * z;

        const double next_price =
            path.back() * std::exp(exponent);

        if (!std::isfinite(next_price) ||
            next_price <= 0.0)
        {
            throw std::overflow_error(
                "Invalid simulated asset price.");
        }

        path.push_back(next_price);
    }

    return path;
}

} // namespace quant