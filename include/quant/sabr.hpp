#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace quant {

struct SABRParameters
{
    double alpha;
    double beta;
    double rho;
    double nu;
};

struct SABRPathPoint
{
    double time;
    double forward;
    double volatility;
};

std::vector<SABRPathPoint> simulate_sabr_path(
    double initial_forward,
    double maturity,
    std::size_t steps,
    const SABRParameters& parameters,
    std::uint64_t seed = 42
);

// Hagan lognormal implied-volatility approximation.
// Requires beta > 0 and positive forward and strike.
double sabr_lognormal_implied_volatility(
    double forward,
    double strike,
    double maturity,
    const SABRParameters& parameters
);

// Hagan normal implied-volatility approximation.
// Requires beta == 0. Negative forwards and strikes are permitted.
double sabr_normal_implied_volatility(
    double forward,
    double strike,
    double maturity,
    const SABRParameters& parameters
);


// Generate a lognormal SABR implied-volatility smile.
// Returns one volatility for each strike, preserving strike order.
std::vector<double> sabr_lognormal_smile(
    double forward,
    const std::vector<double>& strikes,
    double maturity,
    const SABRParameters& parameters
);

// Generate a normal SABR implied-volatility smile.
// Returns one volatility for each strike, preserving strike order.
std::vector<double> sabr_normal_smile(
    double forward,
    const std::vector<double>& strikes,
    double maturity,
    const SABRParameters& parameters
);

} // namespace quant
