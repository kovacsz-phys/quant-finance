#include "quant/local_volatility.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace quant {

namespace {

constexpr double PI = 3.14159265358979323846;

double normal_cdf(double x)
{
    return 0.5 * std::erfc(-x / std::sqrt(2.0));
}

double black_scholes_call(
    double spot,
    double strike,
    double rate,
    double dividend_yield,
    double volatility,
    double maturity)
{
    const double sqrt_t = std::sqrt(maturity);
    const double sigma_sqrt_t = volatility * sqrt_t;

    const double d1 =
        (std::log(spot / strike) +
         (rate - dividend_yield +
          0.5 * volatility * volatility) * maturity)
        / sigma_sqrt_t;

    const double d2 = d1 - sigma_sqrt_t;

    return spot * std::exp(-dividend_yield * maturity)
               * normal_cdf(d1)
         - strike * std::exp(-rate * maturity)
               * normal_cdf(d2);
}

// First derivative at x[i], using a non-uniform three-point stencil.
double first_derivative(
    const std::vector<double>& x,
    const std::vector<double>& f,
    std::size_t i)
{
    const double h_left = x[i] - x[i - 1];
    const double h_right = x[i + 1] - x[i];

    return
        -h_right / (h_left * (h_left + h_right)) * f[i - 1]
        + (h_right - h_left) / (h_left * h_right) * f[i]
        + h_left / (h_right * (h_left + h_right)) * f[i + 1];
}

// Second derivative at x[i], using a non-uniform three-point stencil.
double second_derivative(
    const std::vector<double>& x,
    const std::vector<double>& f,
    std::size_t i)
{
    const double h_left = x[i] - x[i - 1];
    const double h_right = x[i + 1] - x[i];

    return 2.0 *
        (f[i - 1] / (h_left * (h_left + h_right))
         - f[i] / (h_left * h_right)
         + f[i + 1] / (h_right * (h_left + h_right)));
}

} // anonymous namespace

LocalVolatilitySurface::LocalVolatilitySurface(
    const ImpliedVolatilitySurface& implied_volatility_surface,
    double spot,
    double risk_free_rate,
    double dividend_yield)
    : strikes_(implied_volatility_surface.strikes()),
      maturities_(implied_volatility_surface.maturities())
{
    if (!std::isfinite(spot) || spot <= 0.0 ||
        !std::isfinite(risk_free_rate) ||
        !std::isfinite(dividend_yield))
    {
        throw std::invalid_argument(
            "Spot must be positive and all market parameters finite.");
    }

    const std::size_t n_strikes = strikes_.size();
    const std::size_t n_maturities = maturities_.size();

    const double nan = std::numeric_limits<double>::quiet_NaN();

    local_volatilities_.assign(
        n_maturities,
        std::vector<double>(n_strikes, nan));

    // Calculate the call-price surface at every grid point.
    std::vector<std::vector<double>> call_prices(
        n_maturities,
        std::vector<double>(n_strikes));

    for (std::size_t j = 0; j < n_maturities; ++j)
    {
        for (std::size_t i = 0; i < n_strikes; ++i)
        {
            const double strike = strikes_[i];
            const double maturity = maturities_[j];

            const double volatility =
                implied_volatility_surface.interpolate(
                    strike, maturity);

            call_prices[j][i] = black_scholes_call(
                spot,
                strike,
                risk_free_rate,
                dividend_yield,
                volatility,
                maturity);
        }
    }

    // Dupire local volatility is calculated at interior grid points.
    for (std::size_t j = 1; j + 1 < n_maturities; ++j)
    {
        for (std::size_t i = 1; i + 1 < n_strikes; ++i)
        {
            std::vector<double> strike_prices(n_strikes);

            for (std::size_t k = 0; k < n_strikes; ++k)
            {
                strike_prices[k] = call_prices[j][k];
            }

            std::vector<double> maturity_prices(n_maturities);

            for (std::size_t k = 0; k < n_maturities; ++k)
            {
                maturity_prices[k] = call_prices[k][i];
            }

            const double dC_dT =
                first_derivative(
                    maturities_, maturity_prices, j);

            const double dC_dK =
                first_derivative(
                    strikes_, strike_prices, i);

            const double d2C_dK2 =
                second_derivative(
                    strikes_, strike_prices, i);

            const double strike = strikes_[i];
            const double call_price = call_prices[j][i];

            const double numerator =
                dC_dT
                + (risk_free_rate - dividend_yield)
                    * strike * dC_dK
                + dividend_yield * call_price;

            const double denominator =
                0.5 * strike * strike * d2C_dK2;

            const double scale = std::max(
                1.0, std::abs(call_price));

            if (!std::isfinite(numerator) ||
                !std::isfinite(denominator) ||
                denominator <=
                    100.0 * std::numeric_limits<double>::epsilon()
                    * scale)
            {
                continue;
            }

            const double local_variance =
                numerator / denominator;

            if (std::isfinite(local_variance) &&
                local_variance > 0.0)
            {
                local_volatilities_[j][i] =
                    std::sqrt(local_variance);
            }
        }
    }
}

double LocalVolatilitySurface::local_volatility_at_grid_point(
    std::size_t strike_index,
    std::size_t maturity_index) const
{
    if (strike_index >= strikes_.size() ||
        maturity_index >= maturities_.size())
    {
        throw std::out_of_range(
            "Local volatility grid index is out of range.");
    }

    const double volatility =
        local_volatilities_[maturity_index][strike_index];

    if (!std::isfinite(volatility))
    {
        throw std::domain_error(
            "Local volatility is unavailable at this grid point.");
    }

    return volatility;
}

double LocalVolatilitySurface::local_volatility(
    double asset_price,
    double time) const
{
    if (!std::isfinite(asset_price) ||
        !std::isfinite(time) ||
        asset_price <= 0.0 ||
        time < 0.0)
    {
        throw std::invalid_argument(
            "Asset price must be positive and time must be non-negative.");
    }

    if (strikes_.size() < 3 || maturities_.size() < 3)
    {
        throw std::domain_error(
            "At least three strikes and maturities are required.");
    }

    // Only interior grid points contain valid local volatilities.
    const std::size_t n_strikes = strikes_.size();
    const std::size_t n_maturities = maturities_.size();

    // Clamp the asset price and time to the valid interior domain.
    const double min_strike = strikes_[1];
    const double max_strike = strikes_[n_strikes - 2];

    const double min_maturity = maturities_[1];
    const double max_maturity = maturities_[n_maturities - 2];

    const double clamped_price =
        std::clamp(asset_price, min_strike, max_strike);

    const double clamped_time =
        std::clamp(time, min_maturity, max_maturity);

    // Locate the surrounding strike grid points.
    auto strike_upper = std::upper_bound(
        strikes_.begin() + 1,
        strikes_.end() - 1,
        clamped_price);

    std::size_t i1 =
        static_cast<std::size_t>(
            strike_upper - strikes_.begin());

    if (i1 >= n_strikes - 1)
        i1 = n_strikes - 2;

    const std::size_t i0 = i1 - 1;

    // Locate the surrounding maturity grid points.
    auto maturity_upper = std::upper_bound(
        maturities_.begin() + 1,
        maturities_.end() - 1,
        clamped_time);

    std::size_t j1 =
        static_cast<std::size_t>(
            maturity_upper - maturities_.begin());

    if (j1 >= n_maturities - 1)
        j1 = n_maturities - 2;

    const std::size_t j0 = j1 - 1;

    // Retrieve the four surrounding local volatilities.
    const double v00 = local_volatilities_[j0][i0];
    const double v10 = local_volatilities_[j0][i1];
    const double v01 = local_volatilities_[j1][i0];
    const double v11 = local_volatilities_[j1][i1];

    if (!std::isfinite(v00) ||
        !std::isfinite(v10) ||
        !std::isfinite(v01) ||
        !std::isfinite(v11))
    {
        throw std::domain_error(
            "Cannot interpolate unavailable local volatilities.");
    }

    // Interpolate linearly in log-strike.
    const double log_price = std::log(clamped_price);

    const double log_k0 = std::log(strikes_[i0]);
    const double log_k1 = std::log(strikes_[i1]);

    const double wx =
        (log_price - log_k0) / (log_k1 - log_k0);

    // Interpolate linearly in maturity.
    const double t0 = maturities_[j0];
    const double t1 = maturities_[j1];

    const double wt =
        (clamped_time - t0) / (t1 - t0);

    const double lower =
        (1.0 - wx) * v00 + wx * v10;

    const double upper =
        (1.0 - wx) * v01 + wx * v11;

    return (1.0 - wt) * lower + wt * upper;
}

const std::vector<double>&
LocalVolatilitySurface::strikes() const noexcept
{
    return strikes_;
}

const std::vector<double>&
LocalVolatilitySurface::maturities() const noexcept
{
    return maturities_;
}

const std::vector<std::vector<double>>&
LocalVolatilitySurface::local_volatility_grid() const noexcept
{
    return local_volatilities_;
}

} // namespace quant
