#include "quant/local_volatility_monte_carlo.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <stdexcept>
#include <vector>

namespace quant {

MonteCarloResult local_volatility_monte_carlo_price(
    double spot,
    double strike,
    double rate,
    double dividend_yield,
    double maturity,
    std::uint64_t simulations,
    OptionType option_type,
    const LocalVolatilitySurface& local_surface,
    int time_steps,
    std::uint64_t seed,
    bool antithetic_variates)
{
    if (!std::isfinite(spot) ||
        !std::isfinite(strike) ||
        !std::isfinite(rate) ||
        !std::isfinite(dividend_yield) ||
        !std::isfinite(maturity))
    {
        throw std::invalid_argument(
            "All market parameters must be finite.");
    }

    if (spot <= 0.0 || strike <= 0.0 || maturity <= 0.0)
    {
        throw std::invalid_argument(
            "Spot, strike and maturity must be positive.");
    }

    if (simulations < 2)
    {
        throw std::invalid_argument(
            "At least two simulations are required.");
    }

    if (time_steps < 1)
    {
        throw std::invalid_argument(
            "At least one time step is required.");
    }

    if (option_type != OptionType::Call &&
        option_type != OptionType::Put)
    {
        throw std::invalid_argument("Invalid option type.");
    }

    if (antithetic_variates && simulations % 2 != 0)
    {
        throw std::invalid_argument(
            "Antithetic variates require an even simulation count.");
    }

    const double dt =
        maturity / static_cast<double>(time_steps);

    const double sqrt_dt = std::sqrt(dt);

    const double discount =
        std::exp(-rate * maturity);

    if (!std::isfinite(discount))
    {
        throw std::overflow_error(
            "Discount factor is not finite.");
    }

    std::mt19937_64 generator(seed);
    std::normal_distribution<double> normal(0.0, 1.0);

    const std::uint64_t observations =
        antithetic_variates ? simulations / 2 : simulations;

    double mean = 0.0;
    double m2 = 0.0;

        // Simulate one path using a supplied sequence of Gaussian shocks.
    const auto simulate_payoff =
        [&](double sign, const std::vector<double>& shocks)
    {
        double asset_price = spot;

        for (int step = 0; step < time_steps; ++step)
        {
            const double time =
                static_cast<double>(step) * dt;

            const double volatility =
                local_surface.local_volatility(
                    asset_price, time);

            if (!std::isfinite(volatility) || volatility <= 0.0)
            {
                throw std::domain_error(
                    "Invalid local volatility encountered.");
            }

            const double z = sign * shocks[step];

            const double increment =
                (rate - dividend_yield)
                    * asset_price * dt
                + volatility * asset_price * sqrt_dt * z;

            asset_price += increment;

            if (!std::isfinite(asset_price) || asset_price <= 0.0)
            {
                throw std::overflow_error(
                    "Invalid simulated asset price.");
            }
        }

        const double payoff =
            option_type == OptionType::Call
                ? std::max(asset_price - strike, 0.0)
                : std::max(strike - asset_price, 0.0);

        const double discounted_payoff =
            discount * payoff;

        if (!std::isfinite(discounted_payoff))
        {
            throw std::overflow_error(
                "Non-finite discounted payoff.");
        }

        return discounted_payoff;
    };

    std::vector<double> shocks(
        static_cast<std::size_t>(time_steps));

    for (std::uint64_t i = 1; i <= observations; ++i)
    {
        // Generate one sequence of Gaussian shocks.
        for (double& z : shocks)
            z = normal(generator);

        double observation = 0.0;

        if (antithetic_variates)
        {
            const double positive =
                simulate_payoff(1.0, shocks);

            const double negative =
                simulate_payoff(-1.0, shocks);

            observation = 0.5 * (positive + negative);
        }
        else
        {
            observation = simulate_payoff(1.0, shocks);
        }

        // Welford's online mean and variance.
        const double delta = observation - mean;

        mean += delta / static_cast<double>(i);

        const double delta2 = observation - mean;

        m2 += delta * delta2;
    }

    const double sample_variance =
        m2 / static_cast<double>(observations - 1);

    const double standard_error =
        std::sqrt(
            sample_variance / static_cast<double>(observations));

    constexpr double CONFIDENCE_FACTOR = 1.96;

    return {
        mean,
        standard_error,
        mean - CONFIDENCE_FACTOR * standard_error,
        mean + CONFIDENCE_FACTOR * standard_error,
        simulations
    };
}

} // namespace quant