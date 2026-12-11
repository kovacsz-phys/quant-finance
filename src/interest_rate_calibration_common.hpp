#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <stdexcept>

namespace quant::calibration_detail {

using Point = std::array<double, 3>;

struct OptimizerResult
{
    Point point;
    double objective;
    std::size_t iterations;
    bool converged;
};

struct OptimizerOptions
{
    std::size_t max_iterations;
    double tolerance;
};

inline double squared_distance(const Point& a, const Point& b)
{
    double result = 0.0;

    for (std::size_t i = 0; i < 3; ++i)
    {
        const double difference = a[i] - b[i];
        result += difference * difference;
    }

    return result;
}

inline Point add_scaled(
    const Point& a,
    const Point& b,
    double scale)
{
    Point result{};

    for (std::size_t i = 0; i < 3; ++i)
        result[i] = a[i] + scale * b[i];

    return result;
}

template <typename Objective>
OptimizerResult nelder_mead(
    const Point& initial,
    Objective&& objective,
    const OptimizerOptions& options)
{
    if (options.max_iterations == 0)
        throw std::invalid_argument(
            "Maximum iterations must be positive.");

    if (!std::isfinite(options.tolerance) ||
        options.tolerance <= 0.0)
    {
        throw std::invalid_argument(
            "Optimizer tolerance must be finite and positive.");
    }

    for (double coordinate : initial)
    {
        if (!std::isfinite(coordinate) ||
            coordinate < 0.0 || coordinate > 1.0)
        {
            throw std::invalid_argument(
                "Initial optimizer coordinates must lie in [0, 1].");
        }
    }

    constexpr double simplex_step = 0.05;
    constexpr double reflection = 1.0;
    constexpr double expansion = 2.0;
    constexpr double contraction = 0.5;
    constexpr double shrink = 0.5;

    std::array<Point, 4> simplex{};
    std::array<double, 4> values{};

    simplex[0] = initial;

    for (std::size_t i = 0; i < 3; ++i)
    {
        simplex[i + 1] = initial;

        const double direction =
            initial[i] <= 0.5 ? 1.0 : -1.0;

        simplex[i + 1][i] += direction * simplex_step;
    }

    auto evaluate = [&](const Point& point)
    {
        const double value = objective(point);

        return std::isfinite(value)
            ? value
            : std::numeric_limits<double>::infinity();
    };

    for (std::size_t i = 0; i < 4; ++i)
        values[i] = evaluate(simplex[i]);

    auto sort_simplex = [&]()
    {
        for (std::size_t i = 0; i < 4; ++i)
        {
            for (std::size_t j = i + 1; j < 4; ++j)
            {
                if (values[j] < values[i])
                {
                    std::swap(values[i], values[j]);
                    std::swap(simplex[i], simplex[j]);
                }
            }
        }
    };

    auto is_converged = [&]()
    {
        double maximum_distance = 0.0;

        for (std::size_t i = 1; i < 4; ++i)
        {
            maximum_distance = std::max(
                maximum_distance,
                std::sqrt(squared_distance(
                    simplex[0], simplex[i])));
        }

        const double objective_spread =
            values[3] - values[0];

        return std::isfinite(values[0]) &&
            maximum_distance <= options.tolerance &&
            objective_spread <= options.tolerance
                * options.tolerance;
    };

    std::size_t iteration = 0;
    bool converged = false;

    for (; iteration < options.max_iterations; ++iteration)
    {
        sort_simplex();

        if (is_converged())
        {
            converged = true;
            break;
        }

        Point centroid{};

        for (std::size_t i = 0; i < 3; ++i)
        {
            for (std::size_t j = 0; j < 3; ++j)
                centroid[j] += simplex[i][j] / 3.0;
        }

        const Point reflected = add_scaled(
            centroid,
            add_scaled(centroid, simplex[3], -1.0),
            reflection);

        const double reflected_value = evaluate(reflected);

        if (reflected_value < values[0])
        {
            const Point expanded = add_scaled(
                centroid,
                add_scaled(reflected, centroid, -1.0),
                expansion);

            const double expanded_value = evaluate(expanded);

            if (expanded_value < reflected_value)
            {
                simplex[3] = expanded;
                values[3] = expanded_value;
            }
            else
            {
                simplex[3] = reflected;
                values[3] = reflected_value;
            }
        }
        else if (reflected_value < values[2])
        {
            simplex[3] = reflected;
            values[3] = reflected_value;
        }
        else
        {
            const bool outside_contraction =
                reflected_value < values[3];

            const Point contracted = outside_contraction
                ? add_scaled(
                    centroid,
                    add_scaled(reflected, centroid, -1.0),
                    contraction)
                : add_scaled(
                    centroid,
                    add_scaled(simplex[3], centroid, -1.0),
                    contraction);

            const double contracted_value = evaluate(contracted);

            const double comparison_value =
                outside_contraction
                    ? reflected_value
                    : values[3];

            if (contracted_value < comparison_value)
            {
                simplex[3] = contracted;
                values[3] = contracted_value;
            }
            else
            {
                for (std::size_t i = 1; i < 4; ++i)
                {
                    simplex[i] = add_scaled(
                        simplex[0],
                        add_scaled(simplex[i], simplex[0], -1.0),
                        shrink);

                    values[i] = evaluate(simplex[i]);
                }
            }
        }
    }

    sort_simplex();

    if (!std::isfinite(values[0]))
    {
        throw std::runtime_error(
            "Calibration failed to find a finite objective value.");
    }

    if (!converged)
        converged = is_converged();

    return {
        simplex[0],
        values[0],
        iteration,
        converged
    };
}

} // namespace quant::calibration_detail
