#include "quant/sabr_calibration.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace quant {
namespace {

using Point = std::array<double, 3>;

constexpr double alpha_min = 1e-6;
constexpr double alpha_max = 5.0;
constexpr double rho_min = -0.999;
constexpr double rho_max = 0.999;
constexpr double nu_min = 0.0;
constexpr double nu_max = 5.0;

struct Vertex
{
    Point x;
    double value;
};

double clamp_value(double value, double lower, double upper)
{
    return std::clamp(value, lower, upper);
}

// The optimizer works in normalized coordinates in [0, 1].
Point clamp_point(const Point& point)
{
    return {
        clamp_value(point[0], 0.0, 1.0),
        clamp_value(point[1], 0.0, 1.0),
        clamp_value(point[2], 0.0, 1.0)
    };
}

// Convert normalized coordinates into physical SABR parameters.
Point decode_point(const Point& point)
{
    return {
        alpha_min + point[0] * (alpha_max - alpha_min),
        rho_min + point[1] * (rho_max - rho_min),
        nu_min + point[2] * (nu_max - nu_min)
    };
}

double objective(
    const Point& point,
    double forward,
    const std::vector<double>& strikes,
    const std::vector<double>& market_volatilities,
    double maturity,
    double beta)
{
    const Point physical = decode_point(point);

    const SABRParameters parameters{
        physical[0], beta, physical[1], physical[2]
    };

    double sum_squared_error = 0.0;

    try
    {
        for (std::size_t i = 0; i < strikes.size(); ++i)
        {
            const double model_volatility =
                sabr_lognormal_implied_volatility(
                    forward, strikes[i], maturity, parameters);

            const double error =
                model_volatility - market_volatilities[i];

            sum_squared_error += error * error;
        }
    }
    catch (const std::exception&)
    {
        return std::numeric_limits<double>::infinity();
    }

    const double mean_squared_error =
        sum_squared_error / static_cast<double>(strikes.size());

    if (!std::isfinite(mean_squared_error))
    {
        return std::numeric_limits<double>::infinity();
    }

    return mean_squared_error;
}

double distance(const Point& a, const Point& b)
{
    double sum = 0.0;

    for (std::size_t i = 0; i < a.size(); ++i)
    {
        const double difference = a[i] - b[i];
        sum += difference * difference;
    }

    return std::sqrt(sum);
}

} // anonymous namespace

SABRCalibrationResult calibrate_sabr_lognormal(
    double forward,
    const std::vector<double>& strikes,
    const std::vector<double>& market_volatilities,
    double maturity,
    const SABRParameters& initial_guess,
    std::size_t max_iterations,
    double tolerance)
{
    if (!std::isfinite(forward) || forward <= 0.0 ||
        !std::isfinite(maturity) || maturity <= 0.0)
    {
        throw std::invalid_argument(
            "Forward and maturity must be finite and positive.");
    }

    if (strikes.size() != market_volatilities.size() ||
        strikes.size() < 3)
    {
        throw std::invalid_argument(
            "At least three strikes and matching market volatilities are required.");
    }

    if (!std::isfinite(initial_guess.alpha) ||
        !std::isfinite(initial_guess.beta) ||
        !std::isfinite(initial_guess.rho) ||
        !std::isfinite(initial_guess.nu))
    {
        throw std::invalid_argument(
            "Initial SABR parameters must be finite.");
    }

    if (initial_guess.beta <= 0.0 ||
        initial_guess.beta > 1.0)
    {
        throw std::invalid_argument(
            "Lognormal calibration requires 0 < beta <= 1.");
    }

    if (initial_guess.alpha < alpha_min ||
        initial_guess.alpha > alpha_max ||
        initial_guess.rho < rho_min ||
        initial_guess.rho > rho_max ||
        initial_guess.nu < nu_min ||
        initial_guess.nu > nu_max)
    {
        throw std::invalid_argument(
            "Initial guess lies outside the calibration bounds.");
    }

    if (max_iterations == 0 ||
        !std::isfinite(tolerance) || tolerance <= 0.0)
    {
        throw std::invalid_argument(
            "Maximum iterations and tolerance must be positive.");
    }

    for (std::size_t i = 0; i < strikes.size(); ++i)
    {
        if (!std::isfinite(strikes[i]) || strikes[i] <= 0.0 ||
            !std::isfinite(market_volatilities[i]) ||
            market_volatilities[i] <= 0.0)
        {
            throw std::invalid_argument(
                "Strikes and market volatilities must be finite and positive.");
        }

        for (std::size_t j = 0; j < i; ++j)
        {
            if (strikes[i] == strikes[j])
            {
                throw std::invalid_argument(
                    "Calibration strikes must be distinct.");
            }
        }
    }

    const double beta = initial_guess.beta;

    const Point initial{
        (initial_guess.alpha - alpha_min) / (alpha_max - alpha_min),
        (initial_guess.rho - rho_min) / (rho_max - rho_min),
        (initial_guess.nu - nu_min) / (nu_max - nu_min)
    };

    // Construct a four-vertex simplex in three dimensions.
    std::array<Vertex, 4> simplex{};

    simplex[0].x = initial;

    simplex[1].x = clamp_point({
        initial[0] + 0.05,
        initial[1],
        initial[2]
    });

    simplex[2].x = clamp_point({
        initial[0],
        initial[1] + 0.05,
        initial[2]
    });

    simplex[3].x = clamp_point({
        initial[0],
        initial[1],
        initial[2] + 0.05
    });

    // Avoid duplicate vertices when an initial guess is on a bound.
    for (std::size_t i = 1; i < simplex.size(); ++i)
    {
        if (distance(simplex[i].x, simplex[0].x) < 1e-14)
        {
            Point alternative = initial;

            if (i == 1)
            {
                alternative[0] =
                    initial[0] < 0.5
                    ? initial[0] + 0.05
                    : initial[0] - 0.05;
            }
            else if (i == 2)
            {
                alternative[1] =
                    initial[1] < 0.5
                    ? initial[1] + 0.05
                    : initial[1] - 0.05;
            }
            else
            {
                alternative[2] =
                    initial[2] < 0.5
                    ? initial[2] + 0.05
                    : initial[2] - 0.05;
            }

            simplex[i].x = clamp_point(alternative);
        }
    }

    for (auto& vertex : simplex)
    {
        vertex.value = objective(
            vertex.x, forward, strikes,
            market_volatilities, maturity, beta);
    }

    constexpr double reflection = 1.0;
    constexpr double expansion = 2.0;
    constexpr double contraction = 0.5;
    constexpr double shrink = 0.5;

    bool converged = false;
    std::size_t iterations = 0;

    for (; iterations < max_iterations; ++iterations)
    {
        std::sort(
            simplex.begin(), simplex.end(),
            [](const Vertex& a, const Vertex& b)
            {
                return a.value < b.value;
            });

        double maximum_distance = 0.0;

        for (std::size_t i = 1; i < simplex.size(); ++i)
        {
            maximum_distance = std::max(
                maximum_distance,
                distance(simplex[0].x, simplex[i].x));
        }

        const double objective_spread =
            simplex.back().value - simplex.front().value;

        if (maximum_distance <= tolerance &&
            objective_spread <= tolerance * tolerance)
        {
            converged = true;
            break;
        }

        // Centroid of the best three vertices.
        Point centroid{0.0, 0.0, 0.0};

        for (std::size_t i = 0; i < 3; ++i)
        {
            for (std::size_t j = 0; j < 3; ++j)
            {
                centroid[j] += simplex[i].x[j] / 3.0;
            }
        }

        // Reflection.
        Point reflected{};

        for (std::size_t j = 0; j < 3; ++j)
        {
            reflected[j] =
                centroid[j]
                + reflection * (centroid[j] - simplex[3].x[j]);
        }

        reflected = clamp_point(reflected);

        const double reflected_value = objective(
            reflected, forward, strikes,
            market_volatilities, maturity, beta);

        if (reflected_value < simplex[0].value)
        {
            // Expansion.
            Point expanded{};

            for (std::size_t j = 0; j < 3; ++j)
            {
                expanded[j] =
                    centroid[j]
                    + expansion * (reflected[j] - centroid[j]);
            }

            expanded = clamp_point(expanded);

            const double expanded_value = objective(
                expanded, forward, strikes,
                market_volatilities, maturity, beta);

            if (expanded_value < reflected_value)
            {
                simplex[3] = {expanded, expanded_value};
            }
            else
            {
                simplex[3] = {reflected, reflected_value};
            }
        }
        else if (reflected_value < simplex[2].value)
        {
            simplex[3] = {reflected, reflected_value};
        }
        else
        {
            // Outside or inside contraction.
            const bool outside =
                reflected_value < simplex[3].value;

            Point contracted{};

            for (std::size_t j = 0; j < 3; ++j)
            {
                contracted[j] = outside
                    ? centroid[j]
                        + contraction * (reflected[j] - centroid[j])
                    : centroid[j]
                        + contraction * (simplex[3].x[j] - centroid[j]);
            }

            contracted = clamp_point(contracted);

            const double contracted_value = objective(
                contracted, forward, strikes,
                market_volatilities, maturity, beta);

            const double comparison_value =
                outside ? reflected_value : simplex[3].value;

            if (contracted_value < comparison_value)
            {
                simplex[3] = {contracted, contracted_value};
            }
            else
            {
                // Shrink the simplex toward its best vertex.
                for (std::size_t i = 1; i < simplex.size(); ++i)
                {
                    for (std::size_t j = 0; j < 3; ++j)
                    {
                        simplex[i].x[j] =
                            simplex[0].x[j]
                            + shrink * (
                                simplex[i].x[j] - simplex[0].x[j]);
                    }

                    simplex[i].x = clamp_point(simplex[i].x);

                    simplex[i].value = objective(
                        simplex[i].x, forward, strikes,
                        market_volatilities, maturity, beta);
                }
            }
        }
    }

    std::sort(
        simplex.begin(), simplex.end(),
        [](const Vertex& a, const Vertex& b)
        {
            return a.value < b.value;
        });

    const double rmse = std::sqrt(simplex[0].value);
    const Point best = decode_point(simplex[0].x);

    return {
        {
            best[0],
            beta,
            best[1],
            best[2]
        },
        rmse,
        iterations,
        converged
    };
}

} // namespace quant
