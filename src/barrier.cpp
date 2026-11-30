#include "quant/barrier.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>

namespace quant {

MonteCarloResult barrier_option_price(
    double spot,
    double strike,
    double barrier,
    double rate,
    double volatility,
    double maturity,
    std::uint64_t monitoring_steps,
    std::uint64_t simulations,
    OptionType option_type,
    BarrierType barrier_type,
    std::uint64_t seed,
    bool antithetic_variates)
{
    if (!std::isfinite(spot) ||
        !std::isfinite(strike) ||
        !std::isfinite(barrier) ||
        !std::isfinite(rate) ||
        !std::isfinite(volatility) ||
        !std::isfinite(maturity))
    {
        throw std::invalid_argument("All inputs must be finite.");
    }

    if (spot <= 0.0 || strike <= 0.0 || barrier <= 0.0)
    {
        throw std::invalid_argument(
            "Spot, strike, and barrier must be positive.");
    }

    if (volatility <= 0.0 || maturity <= 0.0)
    {
        throw std::invalid_argument(
            "Volatility and maturity must be positive.");
    }

    if (monitoring_steps == 0)
    {
        throw std::invalid_argument(
            "Monitoring steps must be positive.");
    }

    if (simulations < 2)
    {
        throw std::invalid_argument(
            "At least two simulations are required.");
    }

    if (option_type != OptionType::Call &&
        option_type != OptionType::Put)
    {
        throw std::invalid_argument("Invalid option type.");
    }

    if (barrier_type != BarrierType::UpAndOut &&
        barrier_type != BarrierType::DownAndOut &&
        barrier_type != BarrierType::UpAndIn &&
        barrier_type != BarrierType::DownAndIn)
    {
        throw std::invalid_argument("Invalid barrier type.");
    }

    const bool is_up_barrier =
        barrier_type == BarrierType::UpAndOut ||
        barrier_type == BarrierType::UpAndIn;

    const bool is_knock_out =
        barrier_type == BarrierType::UpAndOut ||
        barrier_type == BarrierType::DownAndOut;

    if (is_up_barrier && barrier <= spot)
    {
        throw std::invalid_argument(
            "An up barrier must be above the initial spot price.");
    }

    if (!is_up_barrier && barrier >= spot)
    {
        throw std::invalid_argument(
            "A down barrier must be below the initial spot price.");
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
    {
        throw std::overflow_error(
            "Discount factor is not finite.");
    }

    std::mt19937_64 generator(seed);
    std::normal_distribution<double> normal(0.0, 1.0);

    const auto path_payoff =
        [&](double terminal_price, bool barrier_hit)
    {
        const bool activated =
            is_knock_out ? !barrier_hit : barrier_hit;

        if (!activated)
        {
            return 0.0;
        }

        const double intrinsic =
            option_type == OptionType::Call
                ? std::max(terminal_price - strike, 0.0)
                : std::max(strike - terminal_price, 0.0);

        return discount * intrinsic;
    };

    double mean = 0.0;
    double m2 = 0.0;
    std::uint64_t observations = 0;

    const auto update_statistics = [&](double payoff)
    {
        if (!std::isfinite(payoff))
        {
            throw std::overflow_error(
                "Simulated payoff is not finite.");
        }

        ++observations;

        const double delta = payoff - mean;
        mean += delta / static_cast<double>(observations);
        const double delta2 = payoff - mean;
        m2 += delta * delta2;
    };

    for (std::uint64_t simulation = 0;
         simulation < simulations;
         simulation += antithetic_variates ? 2 : 1)
    {
        double price_positive = spot;
        double price_negative = spot;

        bool hit_positive = false;
        bool hit_negative = false;

        for (std::uint64_t step = 0;
             step < monitoring_steps;
             ++step)
        {
            const double z = normal(generator);

            price_positive *=
                std::exp(drift + diffusion * z);

            if (!std::isfinite(price_positive))
            {
                throw std::overflow_error(
                    "Simulated stock price overflowed.");
            }

            if (is_up_barrier)
            {
                hit_positive =
                    hit_positive || price_positive >= barrier;
            }
            else
            {
                hit_positive =
                    hit_positive || price_positive <= barrier;
            }

            if (antithetic_variates)
            {
                price_negative *=
                    std::exp(drift - diffusion * z);

                if (!std::isfinite(price_negative))
                {
                    throw std::overflow_error(
                        "Simulated stock price overflowed.");
                }

                if (is_up_barrier)
                {
                    hit_negative =
                        hit_negative || price_negative >= barrier;
                }
                else
                {
                    hit_negative =
                        hit_negative || price_negative <= barrier;
                }
            }
        }

        const double payoff_positive =
            path_payoff(price_positive, hit_positive);

        if (antithetic_variates)
        {
            const double payoff_negative =
                path_payoff(price_negative, hit_negative);

            update_statistics(
                0.5 * (payoff_positive + payoff_negative));
        }
        else
        {
            update_statistics(payoff_positive);
        }
    }

    const double sample_variance =
        m2 / static_cast<double>(observations - 1);

    const double standard_error =
        std::sqrt(sample_variance /
                  static_cast<double>(observations));

    return {
        mean,
        standard_error,
        mean - 1.96 * standard_error,
        mean + 1.96 * standard_error,
        simulations
    };
}

}
