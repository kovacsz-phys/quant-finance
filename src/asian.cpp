#include "quant/asian.hpp"

#include <cmath>
#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>
#include <algorithm>

namespace quant {

AsianOptionResult asian_option_price(
    double spot,
    double strike,
    double rate,
    double volatility,
    double maturity,
    std::uint64_t monitoring_steps,
    std::uint64_t simulations,
    OptionType option_type,
    std::uint64_t seed,
    bool antithetic_variates)
{
    if (!std::isfinite(spot) ||
        !std::isfinite(strike) ||
        !std::isfinite(rate) ||
        !std::isfinite(volatility) ||
        !std::isfinite(maturity))
    {
        throw std::invalid_argument(
            "All input parameters must be finite.");
    }

    if (spot <= 0.0)
        throw std::invalid_argument("Spot price must be positive.");

    if (strike <= 0.0)
        throw std::invalid_argument("Strike price must be positive.");

    if (volatility <= 0.0)
        throw std::invalid_argument("Volatility must be positive.");

    if (maturity <= 0.0)
        throw std::invalid_argument("Maturity must be positive.");

    if (monitoring_steps == 0)
        throw std::invalid_argument(
            "Number of monitoring steps must be positive.");

    if (simulations < 2)
        throw std::invalid_argument(
            "At least two simulations are required.");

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
        maturity / static_cast<double>(monitoring_steps);

    const double drift =
        (rate - 0.5 * volatility * volatility) * dt;

    const double diffusion =
        volatility * std::sqrt(dt);

    const double discount =
        std::exp(-rate * maturity);

    std::mt19937_64 generator(seed);
    std::normal_distribution<double> normal(0.0, 1.0);

    const std::uint64_t observations =
        antithetic_variates ? simulations / 2 : simulations;

    double mean = 0.0;
    double m2 = 0.0;

    for (std::uint64_t i = 0; i < observations; ++i)
    {
        double price_positive = spot;
        double price_negative = spot;

        double sum_positive = 0.0;
        double sum_negative = 0.0;

        for (std::uint64_t j = 0; j < monitoring_steps; ++j)
        {
            const double z = normal(generator);

            price_positive *= std::exp(drift + diffusion * z);

            if (!std::isfinite(price_positive))
                throw std::overflow_error(
                    "Invalid simulated asset price.");

            sum_positive += price_positive;

            if (antithetic_variates)
            {
                price_negative *= std::exp(drift - diffusion * z);

                if (!std::isfinite(price_negative))
                    throw std::overflow_error(
                        "Invalid simulated asset price.");

                sum_negative += price_negative;
            }
        }

        const double average_positive =
            sum_positive / static_cast<double>(monitoring_steps);

        double payoff_positive;

        if (option_type == OptionType::Call)
            payoff_positive = std::max(average_positive - strike, 0.0);
        else
            payoff_positive = std::max(strike - average_positive, 0.0);

        double observation_value =
            discount * payoff_positive;

        if (antithetic_variates)
        {
            const double average_negative =
                sum_negative / static_cast<double>(monitoring_steps);

            double payoff_negative;

            if (option_type == OptionType::Call)
                payoff_negative = std::max(average_negative - strike, 0.0);
            else
                payoff_negative = std::max(strike - average_negative, 0.0);

            const double discounted_negative =
                discount * payoff_negative;

            observation_value =
                0.5 * (observation_value + discounted_negative);
        }

        if (!std::isfinite(observation_value))
            throw std::overflow_error("Invalid option payoff.");

        // Welford's online mean and variance.
        const double delta = observation_value - mean;

        mean += delta / static_cast<double>(i + 1);

        const double delta2 = observation_value - mean;

        m2 += delta * delta2;
    }

    const double sample_variance =
        m2 / static_cast<double>(observations - 1);

    const double standard_error =
        std::sqrt(sample_variance / static_cast<double>(observations));

    constexpr double Z_95 = 1.96;

    return {
        mean,
        standard_error,
        mean - Z_95 * standard_error,
        mean + Z_95 * standard_error,
        simulations,
        0.0
    };
}

AsianOptionResult asian_option_price_control_variate(
    double spot,
    double strike,
    double rate,
    double volatility,
    double maturity,
    std::uint64_t monitoring_steps,
    std::uint64_t simulations,
    OptionType option_type,
    std::uint64_t seed,
    bool antithetic_variates)
{
    // Input validation
    if (!std::isfinite(spot) ||
        !std::isfinite(strike) ||
        !std::isfinite(rate) ||
        !std::isfinite(volatility) ||
        !std::isfinite(maturity))
    {
        throw std::invalid_argument(
            "All input parameters must be finite.");
    }

    if (spot <= 0.0)
        throw std::invalid_argument("Spot price must be positive.");

    if (strike <= 0.0)
        throw std::invalid_argument("Strike price must be positive.");

    if (volatility <= 0.0)
        throw std::invalid_argument("Volatility must be positive.");

    if (maturity <= 0.0)
        throw std::invalid_argument("Maturity must be positive.");

    if (monitoring_steps == 0)
        throw std::invalid_argument(
            "Number of monitoring steps must be positive.");

    if (simulations < 2)
        throw std::invalid_argument(
            "At least two simulations are required.");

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
        maturity / static_cast<double>(monitoring_steps);

    const double drift =
        (rate - 0.5 * volatility * volatility) * dt;

    const double diffusion =
        volatility * std::sqrt(dt);

    const double discount =
        std::exp(-rate * maturity);

    if (!std::isfinite(discount))
        throw std::overflow_error("Invalid discount factor.");

    // Exact analytical price of the geometric Asian option.
    const double geometric_price =
        geometric_asian_option_price(
            spot,
            strike,
            rate,
            volatility,
            maturity,
            monitoring_steps,
            option_type);

    std::mt19937_64 generator(seed);
    std::normal_distribution<double> normal(0.0, 1.0);

    const std::uint64_t observations =
        antithetic_variates ? simulations / 2 : simulations;

    // Online bivariate Welford statistics.
    double mean_arithmetic = 0.0;
    double mean_geometric = 0.0;

    double m2_arithmetic = 0.0;
    double m2_geometric = 0.0;
    double co_moment = 0.0;

    for (std::uint64_t i = 0; i < observations; ++i)
    {
        double price_positive = spot;
        double price_negative = spot;

        double arithmetic_sum_positive = 0.0;
        double arithmetic_sum_negative = 0.0;

        double log_sum_positive = 0.0;
        double log_sum_negative = 0.0;

        for (std::uint64_t j = 0; j < monitoring_steps; ++j)
        {
            const double z = normal(generator);

            price_positive *= std::exp(drift + diffusion * z);

            if (!std::isfinite(price_positive) ||
                price_positive <= 0.0)
            {
                throw std::overflow_error(
                    "Invalid simulated asset price.");
            }

            arithmetic_sum_positive += price_positive;
            log_sum_positive += std::log(price_positive);

            if (antithetic_variates)
            {
                price_negative *= std::exp(drift - diffusion * z);

                if (!std::isfinite(price_negative) ||
                    price_negative <= 0.0)
                {
                    throw std::overflow_error(
                        "Invalid simulated asset price.");
                }

                arithmetic_sum_negative += price_negative;
                log_sum_negative += std::log(price_negative);
            }
        }

        const double n =
            static_cast<double>(monitoring_steps);

        // Arithmetic and geometric averages for the positive path.
        const double arithmetic_average_positive =
            arithmetic_sum_positive / n;

        const double geometric_average_positive =
            std::exp(log_sum_positive / n);

        if (!std::isfinite(arithmetic_average_positive) ||
            !std::isfinite(geometric_average_positive))
        {
            throw std::overflow_error(
                "Invalid Asian average.");
        }

        double arithmetic_payoff_positive;
        double geometric_payoff_positive;

        if (option_type == OptionType::Call)
        {
            arithmetic_payoff_positive =
                std::max(arithmetic_average_positive - strike, 0.0);

            geometric_payoff_positive =
                std::max(geometric_average_positive - strike, 0.0);
        }
        else
        {
            arithmetic_payoff_positive =
                std::max(strike - arithmetic_average_positive, 0.0);

            geometric_payoff_positive =
                std::max(strike - geometric_average_positive, 0.0);
        }

        double arithmetic_observation =
            discount * arithmetic_payoff_positive;

        double geometric_observation =
            discount * geometric_payoff_positive;

        if (antithetic_variates)
        {
            const double arithmetic_average_negative =
                arithmetic_sum_negative / n;

            const double geometric_average_negative =
                std::exp(log_sum_negative / n);

            if (!std::isfinite(arithmetic_average_negative) ||
                !std::isfinite(geometric_average_negative))
            {
                throw std::overflow_error(
                    "Invalid Asian average.");
            }

            double arithmetic_payoff_negative;
            double geometric_payoff_negative;

            if (option_type == OptionType::Call)
            {
                arithmetic_payoff_negative =
                    std::max(arithmetic_average_negative - strike, 0.0);

                geometric_payoff_negative =
                    std::max(geometric_average_negative - strike, 0.0);
            }
            else
            {
                arithmetic_payoff_negative =
                    std::max(strike - arithmetic_average_negative, 0.0);

                geometric_payoff_negative =
                    std::max(strike - geometric_average_negative, 0.0);
            }

            // Average each payoff pair before estimating covariance.
            arithmetic_observation =
                0.5 * (
                    arithmetic_observation +
                    discount * arithmetic_payoff_negative);

            geometric_observation =
                0.5 * (
                    geometric_observation +
                    discount * geometric_payoff_negative);
        }

        if (!std::isfinite(arithmetic_observation) ||
            !std::isfinite(geometric_observation))
        {
            throw std::overflow_error(
                "Invalid discounted option payoff.");
        }

        // Online means, variances and covariance.
        const double count = static_cast<double>(i + 1);

        const double delta_arithmetic =
            arithmetic_observation - mean_arithmetic;

        const double delta_geometric =
            geometric_observation - mean_geometric;

        mean_arithmetic += delta_arithmetic / count;
        mean_geometric += delta_geometric / count;

        const double delta_arithmetic_new =
            arithmetic_observation - mean_arithmetic;

        const double delta_geometric_new =
            geometric_observation - mean_geometric;

        m2_arithmetic +=
            delta_arithmetic * delta_arithmetic_new;

        m2_geometric +=
            delta_geometric * delta_geometric_new;

        co_moment +=
            delta_arithmetic * delta_geometric_new;
    }

    // Estimate optimal control-variate coefficient.
    if (m2_geometric <= 0.0 ||
        !std::isfinite(m2_geometric))
    {
        throw std::runtime_error(
            "Cannot estimate control-variate coefficient.");
    }

    const double beta = co_moment / m2_geometric;

    if (!std::isfinite(beta))
        throw std::overflow_error(
            "Invalid control-variate coefficient.");

    // Adjust arithmetic estimate using analytical geometric price.
    const double adjusted_price =
        mean_arithmetic -
        beta * (mean_geometric - geometric_price);

    // Residual sum of squares after optimal linear adjustment.
    double residual_m2 =
        m2_arithmetic -
        (co_moment * co_moment / m2_geometric);

    // Protect against tiny negative values from floating-point rounding.
    if (residual_m2 < 0.0)
    {
        const double tolerance =
            1e-12 * std::max(1.0, m2_arithmetic);

        if (residual_m2 < -tolerance)
            throw std::runtime_error(
                "Invalid control-variate residual variance.");

        residual_m2 = 0.0;
    }

    const double residual_variance =
        residual_m2 / static_cast<double>(observations - 1);

    const double standard_error =
        std::sqrt(
            residual_variance / static_cast<double>(observations));

    if (!std::isfinite(adjusted_price) ||
        !std::isfinite(standard_error))
    {
        throw std::overflow_error(
            "Invalid control-variate estimate.");
    }

    constexpr double Z_95 = 1.96;

    return {
        adjusted_price,
        standard_error,
        adjusted_price - Z_95 * standard_error,
        adjusted_price + Z_95 * standard_error,
        simulations,
        beta
    };
}

double geometric_asian_option_price(
    double spot,
    double strike,
    double rate,
    double volatility,
    double maturity,
    std::uint64_t monitoring_steps,
    OptionType option_type)
{
    if (!std::isfinite(spot) ||
        !std::isfinite(strike) ||
        !std::isfinite(rate) ||
        !std::isfinite(volatility) ||
        !std::isfinite(maturity))
    {
        throw std::invalid_argument(
            "All input parameters must be finite.");
    }

    if (spot <= 0.0)
        throw std::invalid_argument("Spot price must be positive.");

    if (strike <= 0.0)
        throw std::invalid_argument("Strike price must be positive.");

    if (volatility <= 0.0)
        throw std::invalid_argument("Volatility must be positive.");

    if (maturity <= 0.0)
        throw std::invalid_argument("Maturity must be positive.");

    if (monitoring_steps == 0)
        throw std::invalid_argument(
            "Number of monitoring steps must be positive.");

    if (option_type != OptionType::Call &&
        option_type != OptionType::Put)
    {
        throw std::invalid_argument("Invalid option type.");
    }

    const double n = static_cast<double>(monitoring_steps);

    const double log_mean =
        std::log(spot) +
        (rate - 0.5 * volatility * volatility) *
        maturity * (n + 1.0) / (2.0 * n);

    const double log_variance =
        volatility * volatility * maturity *
        (n + 1.0) * (2.0 * n + 1.0) /
        (6.0 * n * n);

    const double log_stddev = std::sqrt(log_variance);

    const double d2 =
        (log_mean - std::log(strike)) / log_stddev;

    const double d1 = d2 + log_stddev;

    const auto normal_cdf = [](double x)
    {
        return 0.5 * std::erfc(-x / std::sqrt(2.0));
    };

    const double expected_geometric_average =
        std::exp(log_mean + 0.5 * log_variance);

    const double discount = std::exp(-rate * maturity);

    double price;

    if (option_type == OptionType::Call)
    {
        price = discount *
            (expected_geometric_average * normal_cdf(d1) -
             strike * normal_cdf(d2));
    }
    else
    {
        price = discount *
            (strike * normal_cdf(-d2) -
             expected_geometric_average * normal_cdf(-d1));
    }

    if (!std::isfinite(price))
        throw std::overflow_error(
            "Invalid geometric Asian option price.");

    return price;
}

} // namespace quant