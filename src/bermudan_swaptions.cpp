#include "quant/interest_rate_derivatives.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

namespace quant {
namespace {

void validate_bermudan_inputs(
    double initial_rate,
    const std::vector<double>& exercise_times,
    const std::vector<double>& payment_times,
    double fixed_rate,
    double notional,
    std::size_t steps,
    std::uint64_t simulations)
{
    if (!std::isfinite(initial_rate) ||
        !std::isfinite(fixed_rate) ||
        !std::isfinite(notional) ||
        notional <= 0.0 ||
        steps == 0 ||
        simulations < 2 ||
        exercise_times.empty() ||
        payment_times.empty())
        throw std::invalid_argument(
            "Invalid Bermudan swaption inputs.");

    double previous = 0.0;

    for (double t : exercise_times)
    {
        if (!std::isfinite(t) || t <= previous)
            throw std::invalid_argument(
                "Exercise times must be positive and increasing.");

        previous = t;
    }

    previous = exercise_times.back();

    for (double t : payment_times)
    {
        if (!std::isfinite(t) || t <= previous)
            throw std::invalid_argument(
                "Payment times must follow the final exercise date "
                "and be strictly increasing.");

        previous = t;
    }
}

double swap_value(
    double rate,
    double exercise_time,
    const std::vector<double>& payment_times,
    double fixed_rate,
    double notional,
    const auto& bond_price)
{
    double annuity = 0.0;
    double previous_time = exercise_time;
    double final_bond = 0.0;

    for (double payment_time : payment_times)
    {
        const double accrual = payment_time - previous_time;
        const double maturity = payment_time - exercise_time;

        const double bond = bond_price(rate, maturity);

        annuity += accrual * bond;
        final_bond = bond;
        previous_time = payment_time;
    }

    return notional *
        (1.0 - final_bond - fixed_rate * annuity);
}

// Solve a 3-by-3 linear system using Gaussian elimination
// with partial pivoting.
bool solve_three_by_three(
    double matrix[3][4],
    double coefficients[3])
{
    for (int column = 0; column < 3; ++column)
    {
        int pivot = column;

        for (int row = column + 1; row < 3; ++row)
        {
            if (std::abs(matrix[row][column]) >
                std::abs(matrix[pivot][column]))
                pivot = row;
        }

        if (std::abs(matrix[pivot][column]) < 1.0e-12)
            return false;

        for (int j = column; j < 4; ++j)
            std::swap(
                matrix[column][j],
                matrix[pivot][j]);

        const double diagonal = matrix[column][column];

        for (int j = column; j < 4; ++j)
            matrix[column][j] /= diagonal;

        for (int row = 0; row < 3; ++row)
        {
            if (row == column)
                continue;

            const double factor = matrix[row][column];

            for (int j = column; j < 4; ++j)
                matrix[row][j] -=
                    factor * matrix[column][j];
        }
    }

    for (int i = 0; i < 3; ++i)
        coefficients[i] = matrix[i][3];

    return true;
}

double estimate_continuation(
    const std::vector<double>& rates,
    const std::vector<double>& targets,
    const std::vector<std::size_t>& eligible,
    std::vector<double>& estimates)
{
    const std::size_t count = eligible.size();

    double mean = 0.0;
    for (std::size_t i : eligible)
        mean += rates[i];

    mean /= static_cast<double>(count);

    double variance = 0.0;
    for (std::size_t i : eligible)
    {
        const double difference = rates[i] - mean;
        variance += difference * difference;
    }

    const double scale = std::sqrt(
        variance / static_cast<double>(count));

    double target_mean = 0.0;
    for (std::size_t i : eligible)
        target_mean += targets[i];

    target_mean /= static_cast<double>(count);

    if (count < 3 || scale < 1.0e-12)
    {
        for (std::size_t i : eligible)
            estimates[i] = target_mean;

        return target_mean;
    }

    double matrix[3][4] = {};

    for (std::size_t i : eligible)
    {
        const double x = (rates[i] - mean) / scale;
        const double basis[3] = {1.0, x, x * x};

        for (int row = 0; row < 3; ++row)
        {
            for (int column = 0; column < 3; ++column)
                matrix[row][column] +=
                    basis[row] * basis[column];

            matrix[row][3] += basis[row] * targets[i];
        }
    }

    double coefficients[3] = {};

    if (!solve_three_by_three(matrix, coefficients))
    {
        for (std::size_t i : eligible)
            estimates[i] = target_mean;

        return target_mean;
    }

    for (std::size_t i : eligible)
    {
        const double x = (rates[i] - mean) / scale;

        estimates[i] =
            coefficients[0] +
            coefficients[1] * x +
            coefficients[2] * x * x;
    }

    return target_mean;
}

void validate_vasicek_parameters(
    const VasicekParameters& p)
{
    if (!std::isfinite(p.mean_reversion_rate) ||
        !std::isfinite(p.long_run_rate) ||
        !std::isfinite(p.volatility) ||
        p.mean_reversion_rate <= 0.0 ||
        p.volatility < 0.0)
        throw std::invalid_argument(
            "Invalid Vasicek parameters.");
}

void validate_cir_parameters(
    double initial_rate,
    const CIRParameters& p)
{
    if (!std::isfinite(initial_rate) ||
        initial_rate < 0.0 ||
        !std::isfinite(p.mean_reversion_rate) ||
        !std::isfinite(p.long_run_rate) ||
        !std::isfinite(p.volatility) ||
        p.mean_reversion_rate <= 0.0 ||
        p.long_run_rate <= 0.0 ||
        p.volatility < 0.0)
        throw std::invalid_argument(
            "Invalid CIR parameters.");
}

auto make_vasicek_transition(
    const VasicekParameters& p)
{
    return [&p](
        double rate,
        double dt,
        std::mt19937_64& generator,
        std::normal_distribution<double>& normal)
    {
        const double decay =
            std::exp(-p.mean_reversion_rate * dt);

        const double variance =
            p.volatility * p.volatility *
            (-std::expm1(
                -2.0 * p.mean_reversion_rate * dt)) /
            (2.0 * p.mean_reversion_rate);

        return p.long_run_rate +
            (rate - p.long_run_rate) * decay +
            std::sqrt(variance) * normal(generator);
    };
}

auto make_cir_transition(
    const CIRParameters& p)
{
    return [&p](
        double rate,
        double dt,
        std::mt19937_64& generator,
        std::normal_distribution<double>&)
    {
        if (p.volatility == 0.0)
        {
            return p.long_run_rate +
                (rate - p.long_run_rate) *
                std::exp(-p.mean_reversion_rate * dt);
        }

        const double sigma_squared =
            p.volatility * p.volatility;

        const double decay =
            std::exp(-p.mean_reversion_rate * dt);

        const double one_minus_decay =
            -std::expm1(-p.mean_reversion_rate * dt);

        const double scale =
            sigma_squared * one_minus_decay /
            (4.0 * p.mean_reversion_rate);

        const double degrees =
            4.0 * p.mean_reversion_rate *
            p.long_run_rate / sigma_squared;

        const double noncentrality =
            4.0 * p.mean_reversion_rate * decay * rate /
            (sigma_squared * one_minus_decay);

        const double poisson_mean =
            0.5 * noncentrality;

        if (!std::isfinite(poisson_mean) ||
            poisson_mean > 1.0e12)
            throw std::overflow_error(
                "CIR noncentrality is too large.");

        std::poisson_distribution<std::uint64_t> poisson(
            poisson_mean);

        const auto count = poisson(generator);

        std::gamma_distribution<double> gamma(
            0.5 * degrees + static_cast<double>(count),
            2.0);

        return scale * gamma(generator);
    };
}

template <typename Transition, typename BondPricer>
MonteCarloResult price_bermudan_swaption(
    double initial_rate,
    const std::vector<double>& exercise_times,
    const std::vector<double>& payment_times,
    double fixed_rate,
    double notional,
    std::size_t steps,
    std::uint64_t simulations,
    std::uint64_t seed,
    bool payer,
    Transition transition,
    BondPricer bond_price)
{
    validate_bermudan_inputs(
        initial_rate, exercise_times, payment_times,
        fixed_rate, notional, steps, simulations);

    const std::size_t n =
        static_cast<std::size_t>(simulations);
    const std::size_t m = exercise_times.size();

    const double dt =
        exercise_times.back() / static_cast<double>(steps);

    std::vector<double> grid;

    for (std::size_t i = 1; i <= steps; ++i)
        grid.push_back(std::min(i * dt, exercise_times.back()));

    for (double t : exercise_times)
        grid.push_back(t);

    std::sort(grid.begin(), grid.end());
    grid.erase(std::unique(grid.begin(), grid.end()), grid.end());

    std::vector<std::size_t> indices;

    for (double t : exercise_times)
    {
        indices.push_back(static_cast<std::size_t>(
            std::lower_bound(grid.begin(), grid.end(), t)
            - grid.begin()));
    }

    std::vector<std::vector<double>> rates(
        m, std::vector<double>(n));

    std::vector<std::vector<double>> integrals(
        m, std::vector<double>(n));

    std::mt19937_64 generator(seed);
    std::normal_distribution<double> normal(0.0, 1.0);

    for (std::size_t path = 0; path < n; ++path)
    {
        double rate = initial_rate;
        double previous_rate = rate;
        double previous_time = 0.0;
        double integral = 0.0;
        std::size_t j = 0;

        for (std::size_t g = 0; g < grid.size(); ++g)
        {
            const double time = grid[g];
            const double interval = time - previous_time;

            rate = transition(
                rate, interval, generator, normal);

            integral +=
                0.5 * (previous_rate + rate) * interval;

            previous_rate = rate;
            previous_time = time;

            if (j < m && g == indices[j])
            {
                rates[j][path] = rate;
                integrals[j][path] = integral;
                ++j;
            }
        }
    }

    std::vector<double> cashflows(n, 0.0);
    std::vector<std::size_t> chosen(n, m);
    std::vector<double> intrinsic(n);
    std::vector<double> targets(n);
    std::vector<double> estimates(n);

    for (std::size_t j = m; j-- > 0;)
    {
        std::vector<std::size_t> eligible;

        for (std::size_t path = 0; path < n; ++path)
        {
            double annuity = 0.0;
            double previous = exercise_times[j];
            double final_bond = 0.0;

            for (double payment : payment_times)
            {
                const double bond = bond_price(
                    rates[j][path],
                    payment - exercise_times[j]);

                annuity += (payment - previous) * bond;
                final_bond = bond;
                previous = payment;
            }

            const double swap = notional *
                (1.0 - final_bond - fixed_rate * annuity);

            intrinsic[path] = payer
                ? std::max(swap, 0.0)
                : std::max(-swap, 0.0);

            targets[path] = 0.0;
            estimates[path] = 0.0;

            if (chosen[path] != m)
            {
                const std::size_t future = chosen[path];

                targets[path] = cashflows[path] *
                    std::exp(
                        -(integrals[future][path] -
                          integrals[j][path]));
            }

            if (intrinsic[path] > 0.0)
                eligible.push_back(path);
        }

        if (eligible.empty())
            continue;

        estimate_continuation(
            rates[j], targets, eligible, estimates);

        for (std::size_t path : eligible)
        {
            if (intrinsic[path] > estimates[path])
            {
                cashflows[path] = intrinsic[path];
                chosen[path] = j;
            }
        }
    }

    double mean = 0.0;
    double m2 = 0.0;

    for (std::size_t path = 0; path < n; ++path)
    {
        double value = 0.0;

        if (chosen[path] != m)
        {
            const std::size_t j = chosen[path];

            value = cashflows[path] *
                std::exp(-integrals[j][path]);
        }

        const double count = static_cast<double>(path + 1);
        const double delta = value - mean;

        mean += delta / count;
        m2 += delta * (value - mean);
    }

    const double variance = m2 / static_cast<double>(n - 1);
    const double error = std::sqrt(variance / static_cast<double>(n));

    return {
        mean,
        error,
        mean - 1.96 * error,
        mean + 1.96 * error,
        simulations
    };
}

} // namespace

MonteCarloResult vasicek_bermudan_payer_swaption_price_mc(
    double initial_rate,
    const std::vector<double>& exercise_times,
    const std::vector<double>& payment_times,
    double fixed_rate,
    double notional,
    std::size_t steps,
    std::uint64_t simulations,
    const VasicekParameters& parameters,
    std::uint64_t seed)
{
    validate_vasicek_parameters(parameters);

    auto transition = make_vasicek_transition(parameters);

    auto bond = [&parameters](double rate, double maturity)
    {
        return vasicek_zero_coupon_bond_price(
            rate, maturity, parameters);
    };

    return price_bermudan_swaption(
        initial_rate, exercise_times, payment_times,
        fixed_rate, notional, steps, simulations,
        seed, true, transition, bond);
}

MonteCarloResult vasicek_bermudan_receiver_swaption_price_mc(
    double initial_rate,
    const std::vector<double>& exercise_times,
    const std::vector<double>& payment_times,
    double fixed_rate,
    double notional,
    std::size_t steps,
    std::uint64_t simulations,
    const VasicekParameters& parameters,
    std::uint64_t seed)
{
    validate_vasicek_parameters(parameters);

    auto transition = make_vasicek_transition(parameters);

    auto bond = [&parameters](double rate, double maturity)
    {
        return vasicek_zero_coupon_bond_price(
            rate, maturity, parameters);
    };

    return price_bermudan_swaption(
        initial_rate, exercise_times, payment_times,
        fixed_rate, notional, steps, simulations,
        seed, false, transition, bond);
}

MonteCarloResult cir_bermudan_payer_swaption_price_mc(
    double initial_rate,
    const std::vector<double>& exercise_times,
    const std::vector<double>& payment_times,
    double fixed_rate,
    double notional,
    std::size_t steps,
    std::uint64_t simulations,
    const CIRParameters& parameters,
    std::uint64_t seed)
{
    validate_cir_parameters(initial_rate, parameters);

    auto transition = make_cir_transition(parameters);

    auto bond = [&parameters](double rate, double maturity)
    {
        return cir_zero_coupon_bond_price(
            rate, maturity, parameters);
    };

    return price_bermudan_swaption(
        initial_rate, exercise_times, payment_times,
        fixed_rate, notional, steps, simulations,
        seed, true, transition, bond);
}

MonteCarloResult cir_bermudan_receiver_swaption_price_mc(
    double initial_rate,
    const std::vector<double>& exercise_times,
    const std::vector<double>& payment_times,
    double fixed_rate,
    double notional,
    std::size_t steps,
    std::uint64_t simulations,
    const CIRParameters& parameters,
    std::uint64_t seed)
{
    validate_cir_parameters(initial_rate, parameters);

    auto transition = make_cir_transition(parameters);

    auto bond = [&parameters](double rate, double maturity)
    {
        return cir_zero_coupon_bond_price(
            rate, maturity, parameters);
    };

    return price_bermudan_swaption(
        initial_rate, exercise_times, payment_times,
        fixed_rate, notional, steps, simulations,
        seed, false, transition, bond);
}

} // namespace quant