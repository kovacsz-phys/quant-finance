#include "quant/volatility_surface.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <stdexcept>
#include <utility>

namespace quant {

namespace {

void validate_axis(
    const std::vector<double>& values,
    const char* name)
{
    if (values.size() < 2)
    {
        throw std::invalid_argument(
            std::string(name) + " must contain at least two values.");
    }

    for (double value : values)
    {
        if (!std::isfinite(value))
        {
            throw std::invalid_argument(
                std::string(name) + " must contain finite values.");
        }

        if (value <= 0.0)
        {
            throw std::invalid_argument(
                std::string(name) + " values must be positive.");
        }
    }

    for (std::size_t i = 1; i < values.size(); ++i)
    {
        if (values[i] <= values[i - 1])
        {
            throw std::invalid_argument(
                std::string(name) + " must be strictly increasing.");
        }
    }
}

struct InterpolationPoint
{
    std::size_t lower_index;
    double weight;
};

InterpolationPoint locate(
    const std::vector<double>& axis,
    double value,
    bool logarithmic)
{
    const double coordinate =
        logarithmic ? std::log(value) : value;

    auto transform = [logarithmic](double x)
    {
        return logarithmic ? std::log(x) : x;
    };

    auto upper = std::lower_bound(
        axis.begin(), axis.end(), value);

    if (upper == axis.begin())
    {
        return {0, 0.0};
    }

    if (upper == axis.end())
    {
        const std::size_t lower = axis.size() - 2;

        const double x0 = transform(axis[lower]);
        const double x1 = transform(axis[lower + 1]);

        return {
            lower,
            (coordinate - x0) / (x1 - x0)
        };
    }

    const std::size_t upper_index =
        static_cast<std::size_t>(upper - axis.begin());

    if (*upper == value)
    {
        if (upper_index == axis.size() - 1)
        {
            return {upper_index - 1, 1.0};
        }

        return {upper_index, 0.0};
    }

    const std::size_t lower = upper_index - 1;

    const double x0 = transform(axis[lower]);
    const double x1 = transform(axis[upper_index]);

    return {
        lower,
        (coordinate - x0) / (x1 - x0)
    };
}

} // anonymous namespace

ImpliedVolatilitySurface::ImpliedVolatilitySurface(
    std::vector<double> strikes,
    std::vector<double> maturities,
    std::vector<std::vector<double>> implied_volatilities)
    : strikes_(std::move(strikes)),
      maturities_(std::move(maturities)),
      implied_volatilities_(std::move(implied_volatilities))
{
    validate_axis(strikes_, "Strike axis");
    validate_axis(maturities_, "Maturity axis");

    if (implied_volatilities_.size() != maturities_.size())
    {
        throw std::invalid_argument(
            "Volatility matrix row count must match the maturity axis.");
    }

    for (const auto& row : implied_volatilities_)
    {
        if (row.size() != strikes_.size())
        {
            throw std::invalid_argument(
                "Volatility matrix column count must match the strike axis.");
        }

        for (double volatility : row)
        {
            if (!std::isfinite(volatility) || volatility <= 0.0)
            {
                throw std::invalid_argument(
                    "Implied volatilities must be finite and positive.");
            }
        }
    }
}

double ImpliedVolatilitySurface::interpolate(
    double strike,
    double maturity) const
{
    if (!std::isfinite(strike) ||
        !std::isfinite(maturity) ||
        strike <= 0.0 ||
        maturity <= 0.0)
    {
        throw std::invalid_argument(
            "Strike and maturity must be finite and positive.");
    }

    if (strike < strikes_.front() ||
        strike > strikes_.back() ||
        maturity < maturities_.front() ||
        maturity > maturities_.back())
    {
        throw std::out_of_range(
            "Interpolation point lies outside the volatility surface.");
    }

    const auto strike_point =
        locate(strikes_, strike, true);

    const auto maturity_point =
        locate(maturities_, maturity, false);

    const std::size_t i = strike_point.lower_index;
    const std::size_t j = maturity_point.lower_index;

    const double wx = strike_point.weight;
    const double wt = maturity_point.weight;

    const double v00 = implied_volatilities_[j][i];
    const double v10 = implied_volatilities_[j][i + 1];
    const double v01 = implied_volatilities_[j + 1][i];
    const double v11 = implied_volatilities_[j + 1][i + 1];

    const double lower =
        (1.0 - wx) * v00 + wx * v10;

    const double upper =
        (1.0 - wx) * v01 + wx * v11;

    return (1.0 - wt) * lower + wt * upper;
}

const std::vector<double>&
ImpliedVolatilitySurface::strikes() const noexcept
{
    return strikes_;
}

const std::vector<double>&
ImpliedVolatilitySurface::maturities() const noexcept
{
    return maturities_;
}

} // namespace quant
