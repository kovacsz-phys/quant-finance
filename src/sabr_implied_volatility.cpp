#include "quant/sabr.hpp"

#include <cmath>
#include <stdexcept>

namespace quant {
namespace {

void validate_sabr_parameters(
    double maturity,
    const SABRParameters& parameters)
{
    if (!std::isfinite(maturity) ||
        !std::isfinite(parameters.alpha) ||
        !std::isfinite(parameters.beta) ||
        !std::isfinite(parameters.rho) ||
        !std::isfinite(parameters.nu))
    {
        throw std::invalid_argument(
            "SABR inputs must be finite.");
    }

    if (maturity <= 0.0)
    {
        throw std::invalid_argument(
            "Maturity must be positive.");
    }

    if (parameters.alpha <= 0.0)
    {
        throw std::invalid_argument(
            "Alpha must be positive.");
    }

    if (parameters.beta < 0.0 || parameters.beta > 1.0)
    {
        throw std::invalid_argument(
            "Beta must be between zero and one.");
    }

    if (parameters.rho <= -1.0 || parameters.rho >= 1.0)
    {
        throw std::invalid_argument(
            "The Hagan approximation requires -1 < rho < 1.");
    }

    if (parameters.nu < 0.0)
    {
        throw std::invalid_argument(
            "Nu cannot be negative.");
    }
}

// Stable evaluation of z / x(z), including its limit at z = 0.
double z_over_x(double z, double rho)
{
    if (std::abs(z) < 1e-5)
    {
        return 1.0
            + 0.5 * rho * z
            + (1.0 / 6.0 - rho * rho / 4.0) * z * z;
    }

    const double x =
        std::asinh(
            (z - rho) / std::sqrt(1.0 - rho * rho))
        + std::atanh(rho);

    if (x == 0.0)
    {
        return 1.0;
    }

    return z / x;
}

void validate_result(double volatility)
{
    if (!std::isfinite(volatility) || volatility <= 0.0)
    {
        throw std::overflow_error(
            "SABR approximation produced an invalid volatility.");
    }
}

} // anonymous namespace

double sabr_lognormal_implied_volatility(
    double forward,
    double strike,
    double maturity,
    const SABRParameters& parameters)
{
    validate_sabr_parameters(maturity, parameters);

    if (parameters.beta <= 0.0)
    {
        throw std::invalid_argument(
            "Lognormal SABR requires beta greater than zero.");
    }

    if (!std::isfinite(forward) ||
        !std::isfinite(strike) ||
        forward <= 0.0 ||
        strike <= 0.0)
    {
        throw std::invalid_argument(
            "Forward and strike must be finite and positive.");
    }

    const double alpha = parameters.alpha;
    const double beta = parameters.beta;
    const double rho = parameters.rho;
    const double nu = parameters.nu;

    const double one_minus_beta = 1.0 - beta;
    const double log_fk = std::log(forward / strike);
    const double fk = forward * strike;

    const double fk_power =
        std::pow(fk, 0.5 * one_minus_beta);

    const double log_fk_squared = log_fk * log_fk;
    const double log_fk_fourth =
        log_fk_squared * log_fk_squared;

    const double denominator_correction =
        1.0
        + one_minus_beta * one_minus_beta
            * log_fk_squared / 24.0
        + std::pow(one_minus_beta, 4)
            * log_fk_fourth / 1920.0;

    const double z =
        (nu / alpha) * fk_power * log_fk;

    const double time_correction =
        one_minus_beta * one_minus_beta
            * alpha * alpha
            / (24.0 * fk_power * fk_power)
        + rho * beta * nu * alpha
            / (4.0 * fk_power)
        + (2.0 - 3.0 * rho * rho)
            * nu * nu / 24.0;

    const double volatility =
        (alpha / (fk_power * denominator_correction))
        * z_over_x(z, rho)
        * (1.0 + time_correction * maturity);

    validate_result(volatility);
    return volatility;
}

double sabr_normal_implied_volatility(
    double forward,
    double strike,
    double maturity,
    const SABRParameters& parameters)
{
    validate_sabr_parameters(maturity, parameters);

    if (parameters.beta != 0.0)
    {
        throw std::invalid_argument(
            "Normal SABR approximation requires beta equal to zero.");
    }

    if (!std::isfinite(forward) || !std::isfinite(strike))
    {
        throw std::invalid_argument(
            "Forward and strike must be finite.");
    }

    const double alpha = parameters.alpha;
    const double rho = parameters.rho;
    const double nu = parameters.nu;

    const double z =
        (nu / alpha) * (forward - strike);

    const double time_correction =
        (2.0 - 3.0 * rho * rho) * nu * nu / 24.0;

    const double volatility =
        alpha
        * z_over_x(z, rho)
        * (1.0 + time_correction * maturity);

    validate_result(volatility);
    return volatility;
}


std::vector<double> sabr_lognormal_smile(
    double forward,
    const std::vector<double>& strikes,
    double maturity,
    const SABRParameters& parameters)
{
    validate_sabr_parameters(maturity, parameters);

    if (parameters.beta <= 0.0)
    {
        throw std::invalid_argument(
            "Lognormal SABR requires beta greater than zero.");
    }

    if (!std::isfinite(forward) || forward <= 0.0)
    {
        throw std::invalid_argument(
            "Forward must be finite and positive.");
    }

    std::vector<double> volatilities;
    volatilities.reserve(strikes.size());

    for (double strike : strikes)
    {
        volatilities.push_back(
            sabr_lognormal_implied_volatility(
                forward, strike, maturity, parameters));
    }

    return volatilities;
}

std::vector<double> sabr_normal_smile(
    double forward,
    const std::vector<double>& strikes,
    double maturity,
    const SABRParameters& parameters)
{
    validate_sabr_parameters(maturity, parameters);

    if (parameters.beta != 0.0)
    {
        throw std::invalid_argument(
            "Normal SABR approximation requires beta equal to zero.");
    }

    if (!std::isfinite(forward))
    {
        throw std::invalid_argument(
            "Forward must be finite.");
    }

    std::vector<double> volatilities;
    volatilities.reserve(strikes.size());

    for (double strike : strikes)
    {
        volatilities.push_back(
            sabr_normal_implied_volatility(
                forward, strike, maturity, parameters));
    }

    return volatilities;
}

} // namespace quant
