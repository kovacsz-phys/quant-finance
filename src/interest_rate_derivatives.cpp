#include "quant/interest_rate_derivatives.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>

namespace quant {
namespace {

template <typename Transition, typename BondPricer>
MonteCarloResult price_caplet_or_floorlet(
    double initial_rate, double reset_time, double payment_time,
    double strike, double notional, std::size_t steps,
    std::uint64_t simulations, std::uint64_t seed,
    bool is_caplet, bool nonnegative_rates,
    Transition transition, BondPricer bond_pricer)
{
    if (!std::isfinite(initial_rate) ||
        !std::isfinite(reset_time) ||
        !std::isfinite(payment_time) ||
        !std::isfinite(strike) ||
        !std::isfinite(notional))
        throw std::invalid_argument("Inputs must be finite.");

    if (reset_time <= 0.0 || payment_time <= reset_time)
        throw std::invalid_argument("Invalid reset or payment time.");

    if (notional <= 0.0 || steps == 0 || simulations < 2)
        throw std::invalid_argument("Invalid notional, steps, or simulations.");

    const double accrual = payment_time - reset_time;
    const double threshold = 1.0 + accrual * strike;

    if (!std::isfinite(threshold) || threshold <= 0.0)
        throw std::invalid_argument("Invalid caplet/floorlet strike.");

    const double dt = reset_time / static_cast<double>(steps);

    if (!std::isfinite(dt) || dt <= 0.0)
        throw std::invalid_argument("Invalid time step.");

    std::mt19937_64 generator(seed);
    std::normal_distribution<double> normal(0.0, 1.0);

    double mean = 0.0;
    double m2 = 0.0;

    for (std::uint64_t i = 1; i <= simulations; ++i)
    {
        double rate = initial_rate;
        double integrated_rate = 0.0;

        for (std::size_t j = 0; j < steps; ++j)
        {
            const double next_rate =
                transition(rate, dt, generator, normal);

            if (!std::isfinite(next_rate) ||
                (nonnegative_rates && next_rate < 0.0))
                throw std::overflow_error("Invalid simulated short rate.");

            integrated_rate += 0.5 * (rate + next_rate) * dt;
            if (!std::isfinite(integrated_rate))
                throw std::overflow_error("Invalid discount integral.");
            rate = next_rate;
        }

        const double discount = std::exp(-integrated_rate);
        if (!std::isfinite(discount))
            throw std::overflow_error("Invalid discount factor.");
        const double bond_price = bond_pricer(
            rate, accrual);

        if (!std::isfinite(bond_price) || bond_price <= 0.0)
            throw std::overflow_error("Invalid zero-coupon bond price.");

        const double intrinsic = is_caplet
            ? std::max(1.0 - threshold * bond_price, 0.0)
            : std::max(threshold * bond_price - 1.0, 0.0);

        const double payoff = notional * discount * intrinsic;

        if (!std::isfinite(payoff))
            throw std::overflow_error("Non-finite derivative payoff.");

        const double delta = payoff - mean;
        mean += delta / static_cast<double>(i);
        m2 += delta * (payoff - mean);
    }

    const double variance = m2 / static_cast<double>(simulations - 1);
    const double standard_error =
        std::sqrt(variance / static_cast<double>(simulations));

    return {
        mean,
        standard_error,
        mean - 1.96 * standard_error,
        mean + 1.96 * standard_error,
        simulations
    };
}

void validate_vasicek(const VasicekParameters& p)
{
    if (!std::isfinite(p.mean_reversion_rate) ||
        !std::isfinite(p.long_run_rate) ||
        !std::isfinite(p.volatility) ||
        p.mean_reversion_rate <= 0.0 || p.volatility < 0.0)
        throw std::invalid_argument("Invalid Vasicek parameters.");
}

void validate_cir(double initial_rate, const CIRParameters& p)
{
    if (!std::isfinite(initial_rate) || initial_rate < 0.0 ||
        !std::isfinite(p.mean_reversion_rate) ||
        !std::isfinite(p.long_run_rate) ||
        !std::isfinite(p.volatility) ||
        p.mean_reversion_rate <= 0.0 ||
        p.long_run_rate <= 0.0 || p.volatility < 0.0)
        throw std::invalid_argument("Invalid CIR parameters.");
}

} // namespace

MonteCarloResult vasicek_caplet_price_mc(
    double r, double t1, double t2, double k, double n,
    std::size_t steps, std::uint64_t simulations,
    const VasicekParameters& p, std::uint64_t seed)
{
    validate_vasicek(p);

    auto transition = [&p](
        double x, double dt, auto& gen, auto& normal)
    {
        const double decay = std::exp(-p.mean_reversion_rate * dt);
        const double variance = p.volatility * p.volatility *
            (-std::expm1(-2.0 * p.mean_reversion_rate * dt)) /
            (2.0 * p.mean_reversion_rate);

        return p.long_run_rate + (x - p.long_run_rate) * decay
            + std::sqrt(variance) * normal(gen);
    };

    auto bond = [&p](double x, double maturity)
    {
        return vasicek_zero_coupon_bond_price(x, maturity, p);
    };

    return price_caplet_or_floorlet(
        r, t1, t2, k, n, steps, simulations, seed,
        true, false, transition, bond);
}

MonteCarloResult vasicek_floorlet_price_mc(
    double r, double t1, double t2, double k, double n,
    std::size_t steps, std::uint64_t simulations,
    const VasicekParameters& p, std::uint64_t seed)
{
    validate_vasicek(p);

    auto transition = [&p](
        double x, double dt, auto& gen, auto& normal)
    {
        const double decay = std::exp(-p.mean_reversion_rate * dt);
        const double variance = p.volatility * p.volatility *
            (-std::expm1(-2.0 * p.mean_reversion_rate * dt)) /
            (2.0 * p.mean_reversion_rate);

        return p.long_run_rate + (x - p.long_run_rate) * decay
            + std::sqrt(variance) * normal(gen);
    };

    auto bond = [&p](double x, double maturity)
    {
        return vasicek_zero_coupon_bond_price(x, maturity, p);
    };

    return price_caplet_or_floorlet(
        r, t1, t2, k, n, steps, simulations, seed,
        false, false, transition, bond);
}

MonteCarloResult cir_caplet_price_mc(
    double r, double t1, double t2, double k, double n,
    std::size_t steps, std::uint64_t simulations,
    const CIRParameters& p, std::uint64_t seed)
{
    validate_cir(r, p);

    auto transition = [&p](
        double x, double dt, auto& gen, auto&)
    {
        const double decay = std::exp(-p.mean_reversion_rate * dt);

        if (p.volatility == 0.0)
            return p.long_run_rate +
                (x - p.long_run_rate) * decay;

        const double one_minus_decay = -std::expm1(
            -p.mean_reversion_rate * dt);

        const double sigma2 = p.volatility * p.volatility;
        const double scale = sigma2 * one_minus_decay /
            (4.0 * p.mean_reversion_rate);

        const double degrees = 4.0 * p.mean_reversion_rate *
            p.long_run_rate / sigma2;

        const double noncentrality =
            4.0 * p.mean_reversion_rate * decay * x /
            (sigma2 * one_minus_decay);

        const double poisson_mean = 0.5 * noncentrality;

        if (!std::isfinite(poisson_mean) || poisson_mean > 1.0e12)
            throw std::overflow_error("CIR noncentrality is too large.");

        std::poisson_distribution<std::uint64_t> poisson(poisson_mean);
        const auto count = poisson(gen);

        std::gamma_distribution<double> gamma(
            0.5 * degrees + static_cast<double>(count), 2.0);

        return scale * gamma(gen);
    };

    auto bond = [&p](double x, double maturity)
    {
        return cir_zero_coupon_bond_price(x, maturity, p);
    };

    return price_caplet_or_floorlet(
        r, t1, t2, k, n, steps, simulations, seed,
        true, true, transition, bond);
}

MonteCarloResult cir_floorlet_price_mc(
    double r, double t1, double t2, double k, double n,
    std::size_t steps, std::uint64_t simulations,
    const CIRParameters& p, std::uint64_t seed)
{
    validate_cir(r, p);

    auto transition = [&p](
        double x, double dt, auto& gen, auto&)
    {
        const double decay = std::exp(-p.mean_reversion_rate * dt);

        if (p.volatility == 0.0)
            return p.long_run_rate +
                (x - p.long_run_rate) * decay;

        const double one_minus_decay = -std::expm1(
            -p.mean_reversion_rate * dt);

        const double sigma2 = p.volatility * p.volatility;
        const double scale = sigma2 * one_minus_decay /
            (4.0 * p.mean_reversion_rate);

        const double degrees = 4.0 * p.mean_reversion_rate *
            p.long_run_rate / sigma2;

        const double noncentrality =
            4.0 * p.mean_reversion_rate * decay * x /
            (sigma2 * one_minus_decay);

        const double poisson_mean = 0.5 * noncentrality;

        if (!std::isfinite(poisson_mean) || poisson_mean > 1.0e12)
            throw std::overflow_error("CIR noncentrality is too large.");

        std::poisson_distribution<std::uint64_t> poisson(poisson_mean);
        const auto count = poisson(gen);

        std::gamma_distribution<double> gamma(
            0.5 * degrees + static_cast<double>(count), 2.0);

        return scale * gamma(gen);
    };

    auto bond = [&p](double x, double maturity)
    {
        return cir_zero_coupon_bond_price(x, maturity, p);
    };

    return price_caplet_or_floorlet(
        r, t1, t2, k, n, steps, simulations, seed,
        false, true, transition, bond);
}

} // namespace quant
