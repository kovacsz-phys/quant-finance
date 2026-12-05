#include "quant/heston_monte_carlo.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <stdexcept>
#include <vector>

namespace quant {

namespace {

double simulate_heston_terminal(
    double spot,
    double rate,
    double dividend_yield,
    double dt,
    double sqrt_dt,
    double orthogonal_weight,
    const HestonParameters& parameters,
    const std::vector<double>& variance_shocks,
    const std::vector<double>& independent_shocks,
    double shock_sign)
{
    double asset = spot;
    double variance = parameters.initial_variance;

    for (std::size_t j = 0; j < variance_shocks.size(); ++j)
    {
        const double positive_variance =
            std::max(variance, 0.0);

        const double zv = shock_sign * variance_shocks[j];
        const double zi = shock_sign * independent_shocks[j];

        const double za =
            parameters.correlation * zv +
            orthogonal_weight * zi;

        const double next_variance =
            variance +
            parameters.mean_reversion_rate *
                (parameters.long_run_variance -
                 positive_variance) * dt +
            parameters.volatility_of_variance *
                std::sqrt(positive_variance * dt) * zv;

        const double exponent =
            (rate - dividend_yield -
             0.5 * positive_variance) * dt +
            std::sqrt(positive_variance * dt) * za;

        const double next_asset =
            asset * std::exp(exponent);

        if (!std::isfinite(next_asset) ||
            next_asset <= 0.0 ||
            !std::isfinite(next_variance))
        {
            throw std::overflow_error(
                "Invalid Heston simulation state.");
        }

        asset = next_asset;
        variance = next_variance;
    }

    return asset;
}

} // anonymous namespace

MonteCarloResult heston_monte_carlo_price(
    double spot,
    double strike,
    double rate,
    double dividend_yield,
    double maturity,
    std::uint64_t simulations,
    std::size_t steps,
    OptionType option_type,
    const HestonParameters& parameters,
    std::uint64_t seed,
    bool antithetic_variates)
{
    if (!std::isfinite(spot) ||
        !std::isfinite(strike) ||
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
            "All input parameters must be finite.");
    }

    if (spot <= 0.0 || strike <= 0.0)
        throw std::invalid_argument(
            "Spot and strike must be positive.");

    if (maturity <= 0.0)
        throw std::invalid_argument(
            "Maturity must be positive.");

    if (simulations < 2)
        throw std::invalid_argument(
            "At least two simulations are required.");

    if (steps == 0)
        throw std::invalid_argument(
            "At least one time step is required.");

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

    if (antithetic_variates && simulations < 4)
    {
        throw std::invalid_argument(
            "At least four simulations are required with antithetic variates.");
    }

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
        std::sqrt(std::max(
            0.0,
            1.0 - parameters.correlation *
                  parameters.correlation));

    const double discount =
        std::exp(-rate * maturity);

    if (!std::isfinite(discount))
        throw std::overflow_error("Invalid discount factor.");

    std::mt19937_64 generator(seed);
    std::normal_distribution<double> normal(0.0, 1.0);

    const std::uint64_t observations =
        antithetic_variates ? simulations / 2 : simulations;

    double mean = 0.0;
    double m2 = 0.0;

    std::vector<double> variance_shocks(steps);
    std::vector<double> independent_shocks(steps);

    for (std::uint64_t i = 1; i <= observations; ++i)
    {
        for (std::size_t j = 0; j < steps; ++j)
        {
            variance_shocks[j] = normal(generator);
            independent_shocks[j] = normal(generator);
        }

        double observation = 0.0;

        if (antithetic_variates)
        {
            const double positive_terminal =
                simulate_heston_terminal(
                    spot, rate, dividend_yield,
                    dt, sqrt_dt, orthogonal_weight,
                    parameters,
                    variance_shocks, independent_shocks, 1.0);

            const double negative_terminal =
                simulate_heston_terminal(
                    spot, rate, dividend_yield,
                    dt, sqrt_dt, orthogonal_weight,
                    parameters,
                    variance_shocks, independent_shocks, -1.0);

            const auto payoff = [&](double terminal)
            {
                if (option_type == OptionType::Call)
                    return std::max(terminal - strike, 0.0);

                return std::max(strike - terminal, 0.0);
            };

            observation =
                0.5 * discount *
                (payoff(positive_terminal) +
                 payoff(negative_terminal));
        }
        else
        {
            const double terminal =
                simulate_heston_terminal(
                    spot, rate, dividend_yield,
                    dt, sqrt_dt, orthogonal_weight,
                    parameters,
                    variance_shocks, independent_shocks, 1.0);

            const double payoff =
                option_type == OptionType::Call
                    ? std::max(terminal - strike, 0.0)
                    : std::max(strike - terminal, 0.0);

            observation = discount * payoff;
        }

        if (!std::isfinite(observation))
            throw std::overflow_error(
                "Non-finite discounted option payoff.");

        const double delta = observation - mean;

        mean += delta / static_cast<double>(i);

        const double delta2 = observation - mean;

        m2 += delta * delta2;
    }

    const double sample_variance =
        m2 / static_cast<double>(observations - 1);

    const double standard_error =
        std::sqrt(sample_variance /
                  static_cast<double>(observations));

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