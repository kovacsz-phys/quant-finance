#include "quant/finite_difference.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace quant {
namespace {

void validate_inputs(
    double spot,
    double strike,
    double rate,
    double volatility,
    double maturity,
    OptionType option_type,
    FiniteDifferenceScheme scheme,
    std::size_t log_price_steps,
    std::size_t time_steps)
{
    if (!std::isfinite(spot) || !std::isfinite(strike) ||
        !std::isfinite(rate) || !std::isfinite(volatility) ||
        !std::isfinite(maturity)) {
        throw std::invalid_argument("All inputs must be finite.");
    }

    if (spot <= 0.0 || strike <= 0.0) {
        throw std::invalid_argument("Spot and strike must be positive.");
    }

    if (volatility <= 0.0 || maturity <= 0.0) {
        throw std::invalid_argument(
            "Volatility and maturity must be positive.");
    }

    if (log_price_steps < 2 || time_steps < 1) {
        throw std::invalid_argument(
            "At least two log-price steps and one time step are required.");
    }

    if (log_price_steps >= std::vector<double>().max_size()) {
        throw std::invalid_argument(
            "The log-price grid is too large.");
    }

    if (option_type != OptionType::Call &&
        option_type != OptionType::Put) {
        throw std::invalid_argument("Invalid option type.");
    }

    if (scheme != FiniteDifferenceScheme::ExplicitEuler &&
        scheme != FiniteDifferenceScheme::ImplicitEuler &&
        scheme != FiniteDifferenceScheme::CrankNicolson) {
        throw std::invalid_argument("Invalid finite-difference scheme.");
    }
}

double payoff(double stock, double strike, OptionType option_type)
{
    if (option_type == OptionType::Call) {
        return std::max(stock - strike, 0.0);
    }

    return std::max(strike - stock, 0.0);
}

double lower_boundary(
    double strike,
    double rate,
    double tau,
    OptionType option_type)
{
    if (option_type == OptionType::Put) {
        return strike * std::exp(-rate * tau);
    }

    return 0.0;
}

double upper_boundary(
    double strike,
    double rate,
    double x_max,
    double tau,
    OptionType option_type)
{
    if (option_type == OptionType::Call) {
        const double stock_max = strike * std::exp(x_max);
        return std::max(stock_max - strike * std::exp(-rate * tau), 0.0);
    }

    return 0.0;
}

std::vector<double> solve_tridiagonal(
    std::vector<double> lower,
    std::vector<double> diagonal,
    std::vector<double> upper,
    std::vector<double> rhs)
{
    const std::size_t n = diagonal.size();

    for (std::size_t i = 1; i < n; ++i) {
        if (std::abs(diagonal[i - 1]) <=
            std::numeric_limits<double>::epsilon()) {
            throw std::runtime_error(
                "Singular tridiagonal system encountered.");
        }

        const double factor = lower[i] / diagonal[i - 1];
        diagonal[i] -= factor * upper[i - 1];
        rhs[i] -= factor * rhs[i - 1];
    }

    if (std::abs(diagonal[n - 1]) <=
        std::numeric_limits<double>::epsilon()) {
        throw std::runtime_error(
            "Singular tridiagonal system encountered.");
    }

    std::vector<double> solution(n);
    solution[n - 1] = rhs[n - 1] / diagonal[n - 1];

    for (std::size_t i = n - 1; i-- > 0;) {
        solution[i] =
            (rhs[i] - upper[i] * solution[i + 1]) / diagonal[i];
    }

    return solution;
}

} // namespace

FiniteDifferenceResult finite_difference_price(
    double spot,
    double strike,
    double rate,
    double volatility,
    double maturity,
    OptionType option_type,
    FiniteDifferenceScheme scheme,
    std::size_t log_price_steps,
    std::size_t time_steps)
{
    validate_inputs(
        spot, strike, rate, volatility, maturity,
        option_type, scheme, log_price_steps, time_steps);

    const double sigma_squared = volatility * volatility;

    if (!std::isfinite(sigma_squared)) {
        throw std::invalid_argument(
            "Volatility is too large for numerical calculations.");
    }

    const double drift = rate - 0.5 * sigma_squared;
    const double diffusion = 0.5 * sigma_squared;

    if (!std::isfinite(drift) || !std::isfinite(diffusion)) {
        throw std::invalid_argument(
            "Derived PDE coefficients are not finite.");
    }

    const double log_spot = std::log(spot) - std::log(strike);

    const double width =
        1.0 + 5.0 * volatility * std::sqrt(maturity) +
        std::abs(drift) * maturity;

    if (!std::isfinite(log_spot) || !std::isfinite(width)) {
        throw std::invalid_argument(
            "Log-price grid parameters are not finite.");
    }

    const double x_min = std::min(log_spot, 0.0) - width;
    const double x_max = std::max(log_spot, 0.0) + width;

    if (std::log(strike) + x_max >
        std::log(std::numeric_limits<double>::max())) {
        throw std::invalid_argument(
            "Upper stock-price grid boundary would overflow.");
    }

    if (!std::isfinite(x_min) || !std::isfinite(x_max)) {
        throw std::invalid_argument(
            "Log-price grid boundaries are not finite.");
    }

    const double dx =
        (x_max - x_min) / static_cast<double>(log_price_steps);
    const double dt = maturity / static_cast<double>(time_steps);

    if (!std::isfinite(dx) || dx <= 0.0 ||
        !std::isfinite(dt) || dt <= 0.0) {
        throw std::invalid_argument(
            "Invalid spatial or temporal grid spacing.");
    }

    const double lower_coefficient =
        diffusion / (dx * dx) - drift / (2.0 * dx);
    const double middle_coefficient =
        -2.0 * diffusion / (dx * dx) - rate;
    const double upper_coefficient =
        diffusion / (dx * dx) + drift / (2.0 * dx);

    if (!std::isfinite(lower_coefficient) ||
        !std::isfinite(middle_coefficient) ||
        !std::isfinite(upper_coefficient)) {
        throw std::invalid_argument(
            "Finite-difference coefficients are not finite.");
    }

    const double explicit_lower = dt * lower_coefficient;
    const double explicit_middle = 1.0 + dt * middle_coefficient;
    const double explicit_upper = dt * upper_coefficient;

    if (!std::isfinite(explicit_lower) ||
        !std::isfinite(explicit_middle) ||
        !std::isfinite(explicit_upper)) {
        throw std::invalid_argument(
            "Finite-difference update weights are not finite.");
    }

    if (scheme == FiniteDifferenceScheme::ExplicitEuler) {
        constexpr double tolerance = 1e-12;

        if (explicit_lower < -tolerance ||
            explicit_middle < -tolerance ||
            explicit_upper < -tolerance) {
            throw std::invalid_argument(
                "Explicit Euler stability condition not satisfied. "
                "Increase log_price_steps to reduce the log-price spacing, "
                "and/or increase time_steps to reduce the time step.");
        }
    }

    std::vector<double> values(log_price_steps + 1);

    for (std::size_t j = 0; j <= log_price_steps; ++j) {
        const double x = x_min + static_cast<double>(j) * dx;
        const double stock = strike * std::exp(x);
        values[j] = payoff(stock, strike, option_type);
    }

    const std::size_t interior_size = log_price_steps - 1;

    std::vector<double> lower(interior_size, 0.0);
    std::vector<double> diagonal(interior_size, 0.0);
    std::vector<double> upper(interior_size, 0.0);

    if (scheme == FiniteDifferenceScheme::ImplicitEuler) {
        for (std::size_t j = 0; j < interior_size; ++j) {
            lower[j] = -dt * lower_coefficient;
            diagonal[j] = 1.0 - dt * middle_coefficient;
            upper[j] = -dt * upper_coefficient;
        }
    } else if (scheme == FiniteDifferenceScheme::CrankNicolson) {
        for (std::size_t j = 0; j < interior_size; ++j) {
            lower[j] = -0.5 * dt * lower_coefficient;
            diagonal[j] = 1.0 - 0.5 * dt * middle_coefficient;
            upper[j] = -0.5 * dt * upper_coefficient;
        }
    }

    std::vector<double> rhs(interior_size);

    for (std::size_t n = 0; n < time_steps; ++n) {
        const double tau_old = static_cast<double>(n) * dt;
        const double tau_new = static_cast<double>(n + 1) * dt;

        const double old_left =
            lower_boundary(strike, rate, tau_old, option_type);
        const double old_right =
            upper_boundary(strike, rate, x_max, tau_old, option_type);

        const double new_left =
            lower_boundary(strike, rate, tau_new, option_type);
        const double new_right =
            upper_boundary(strike, rate, x_max, tau_new, option_type);

        values.front() = old_left;
        values.back() = old_right;

        if (scheme == FiniteDifferenceScheme::ExplicitEuler) {
            std::vector<double> next_values = values;

            for (std::size_t j = 1; j < log_price_steps; ++j) {
                next_values[j] =
                    explicit_lower * values[j - 1] +
                    explicit_middle * values[j] +
                    explicit_upper * values[j + 1];
            }

            next_values.front() = new_left;
            next_values.back() = new_right;
            values.swap(next_values);
        } else {
            for (std::size_t j = 1; j < log_price_steps; ++j) {
                const std::size_t i = j - 1;

                if (scheme == FiniteDifferenceScheme::ImplicitEuler) {
                    rhs[i] = values[j];
                } else {
                    rhs[i] =
                        0.5 * dt * lower_coefficient * values[j - 1] +
                        (1.0 + 0.5 * dt * middle_coefficient) * values[j] +
                        0.5 * dt * upper_coefficient * values[j + 1];
                }
            }

            if (scheme == FiniteDifferenceScheme::ImplicitEuler) {
                rhs.front() += dt * lower_coefficient * new_left;
                rhs.back() += dt * upper_coefficient * new_right;
            } else {
                rhs.front() +=
                    0.5 * dt * lower_coefficient * new_left;
                rhs.back() +=
                    0.5 * dt * upper_coefficient * new_right;
            }

            const std::vector<double> solution =
                solve_tridiagonal(lower, diagonal, upper, rhs);

            for (std::size_t j = 1; j < log_price_steps; ++j) {
                values[j] = solution[j - 1];
            }

            values.front() = new_left;
            values.back() = new_right;
        }
    }

    const double target_x = std::log(spot) - std::log(strike);
    const double grid_position = (target_x - x_min) / dx;

    const std::size_t left_index =
        std::min(static_cast<std::size_t>(grid_position), log_price_steps - 1);

    const double fraction = grid_position -
        static_cast<double>(left_index);

    const double price =
        values[left_index] * (1.0 - fraction) +
        values[left_index + 1] * fraction;

    return {
        price,
        dx,
        dt,
        log_price_steps,
        time_steps
    };
}

} // namespace quant
