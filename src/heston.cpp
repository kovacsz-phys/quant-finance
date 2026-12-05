#include "quant/heston.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <stdexcept>

namespace quant {

std::vector<HestonPathPoint> simulate_heston_path(
    double spot,
    double rate,
    double dividend_yield,
    double maturity,
    std::size_t steps,
    const HestonParameters& parameters,
    std::uint64_t seed)
{
    if (!std::isfinite(spot) ||
        !std::isfinite(rate) ||
        !std::isfinite(dividend_yield) ||
        !std::isfinite(maturity) ||
        !std::isfinite(parameters.initial_variance) ||
        !std::isfinite(parameters.mean_reversion_rate) ||
        !std::isfinite(parameters.long_run_variance) ||
        !std::isfinite(parameters.volatility_of_variance) ||
        !std::isfinite(parameters.correlation))
    {
        throw std::invalid_argument(
            "All Heston parameters must be finite.");
    }

    if (spot <= 0.0)
        throw std::invalid_argument("Spot must be positive.");

    if (maturity <= 0.0)
        throw std::invalid_argument("Maturity must be positive.");

    if (steps == 0)
        throw std::invalid_argument("Steps must be positive.");

    if (parameters.initial_variance < 0.0 ||
        parameters.mean_reversion_rate <= 0.0 ||
        parameters.long_run_variance <= 0.0 ||
        parameters.volatility_of_variance < 0.0 ||
        parameters.correlation < -1.0 ||
        parameters.correlation > 1.0)
    {
        throw std::invalid_argument(
            "Invalid Heston model parameters.");
    }

    const double dt =
        maturity / static_cast<double>(steps);

    const double sqrt_dt = std::sqrt(dt);

    const double orthogonal_weight =
        std::sqrt(
            std::max(
                0.0,
                1.0 - parameters.correlation *
                      parameters.correlation));

    std::mt19937_64 generator(seed);
    std::normal_distribution<double> normal(0.0, 1.0);

    std::vector<HestonPathPoint> path;
    path.reserve(steps + 1);

    double asset_price = spot;
    double variance = parameters.initial_variance;

    path.push_back({0.0, asset_price, variance});

    for (std::size_t i = 0; i < steps; ++i)
    {
        const double positive_variance =
            std::max(variance, 0.0);

        const double z_variance = normal(generator);
        const double z_independent = normal(generator);

        const double z_asset =
            parameters.correlation * z_variance +
            orthogonal_weight * z_independent;

        const double variance_diffusion =
            parameters.volatility_of_variance *
            std::sqrt(positive_variance * dt) *
            z_variance;

        const double next_variance =
            variance +
            parameters.mean_reversion_rate *
                (parameters.long_run_variance -
                 positive_variance) * dt +
            variance_diffusion;

        const double asset_exponent =
            (rate - dividend_yield -
             0.5 * positive_variance) * dt +
            std::sqrt(positive_variance * dt) *
                z_asset;

        const double next_asset_price =
            asset_price * std::exp(asset_exponent);

        if (!std::isfinite(next_asset_price) ||
            next_asset_price <= 0.0 ||
            !std::isfinite(next_variance))
        {
            throw std::overflow_error(
                "Invalid Heston path state.");
        }

        asset_price = next_asset_price;
        variance = next_variance;

        path.push_back({
            static_cast<double>(i + 1) * dt,
            asset_price,
            variance
        });
    }

    return path;
}

} // namespace quant
