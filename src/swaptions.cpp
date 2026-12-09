#include "quant/interest_rate_derivatives.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <stdexcept>
#include <vector>

namespace quant {
namespace {

template <typename Transition, typename BondPricer>
MonteCarloResult price_swaption(
    double initial_rate,
    double expiry,
    const std::vector<double>& payment_times,
    double fixed_rate,
    double notional,
    std::size_t steps,
    std::uint64_t simulations,
    std::uint64_t seed,
    bool is_payer,
    bool nonnegative_rates,
    Transition transition,
    BondPricer bond_pricer)
{
    if (!std::isfinite(initial_rate) ||
        !std::isfinite(expiry) ||
        !std::isfinite(fixed_rate) ||
        !std::isfinite(notional))
        throw std::invalid_argument("Inputs must be finite.");

    if (expiry <= 0.0 || notional <= 0.0 ||
        steps == 0 || simulations < 2)
        throw std::invalid_argument(
            "Invalid expiry, notional, steps, or simulations.");

    if (payment_times.empty())
        throw std::invalid_argument(
            "At least one swap payment date is required.");

    if (nonnegative_rates && initial_rate < 0.0)
        throw std::invalid_argument(
            "Initial CIR rate must be nonnegative.");

    std::vector<double> accruals;
    std::vector<double> maturities;

    accruals.reserve(payment_times.size());
    maturities.reserve(payment_times.size());

    double previous_time = expiry;

    for (double payment_time : payment_times)
    {
        if (!std::isfinite(payment_time) ||
            payment_time <= previous_time)
            throw std::invalid_argument(
                "Payment dates must be finite, strictly increasing, "
                "and greater than expiry.");

        accruals.push_back(payment_time - previous_time);
        maturities.push_back(payment_time - expiry);

        previous_time = payment_time;
    }

    const double dt = expiry / static_cast<double>(steps);

    if (!std::isfinite(dt) || dt <= 0.0)
        throw std::invalid_argument("Invalid simulation time step.");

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
                throw std::overflow_error(
                    "Invalid simulated short rate.");

            integrated_rate +=
                0.5 * (rate + next_rate) * dt;

            if (!std::isfinite(integrated_rate))
                throw std::overflow_error(
                    "Invalid discount integral.");

            rate = next_rate;
        }

        const double discount = std::exp(-integrated_rate);

        if (!std::isfinite(discount))
            throw std::overflow_error("Invalid discount factor.");

        double fixed_leg_annuity = 0.0;
        double final_bond_price = 0.0;

        for (std::size_t j = 0; j < maturities.size(); ++j)
        {
            const double bond_price =
                bond_pricer(rate, maturities[j]);

            if (!std::isfinite(bond_price) || bond_price <= 0.0)
                throw std::overflow_error(
                    "Invalid zero-coupon bond price.");

            fixed_leg_annuity += accruals[j] * bond_price;
            final_bond_price = bond_price;

            if (!std::isfinite(fixed_leg_annuity))
                throw std::overflow_error(
                "Invalid fixed-leg annuity.");
        }

        // Value of the payer's underlying swap at expiry:
        // N * (1 - P(T0,Tn) - K * sum(delta_i * P(T0,Ti))).
        const double swap_value =
            1.0 - final_bond_price
            - fixed_rate * fixed_leg_annuity;

        const double intrinsic = is_payer
            ? std::max(swap_value, 0.0)
            : std::max(-swap_value, 0.0);

        const double payoff =
            notional * discount * intrinsic;

        if (!std::isfinite(payoff))
            throw std::overflow_error(
                "Non-finite swaption payoff.");

        const double delta = payoff - mean;
        mean += delta / static_cast<double>(i);
        m2 += delta * (payoff - mean);
    }

    const double variance =
        m2 / static_cast<double>(simulations - 1);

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
        p.mean_reversion_rate <= 0.0 ||
        p.volatility < 0.0)
        throw std::invalid_argument("Invalid Vasicek parameters.");
}

void validate_cir(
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
        throw std::invalid_argument("Invalid CIR parameters.");
}

auto make_vasicek_transition(const VasicekParameters& p)
{
    return [&p](
        double rate,
        double dt,
        auto& generator,
        auto& normal)
    {
        const double decay =
            std::exp(-p.mean_reversion_rate * dt);

        const double variance =
            p.volatility * p.volatility *
            (-std::expm1(
                -2.0 * p.mean_reversion_rate * dt)) /
            (2.0 * p.mean_reversion_rate);

        return p.long_run_rate
            + (rate - p.long_run_rate) * decay
            + std::sqrt(variance) * normal(generator);
    };
}

auto make_cir_transition(const CIRParameters& p)
{
    return [&p](
        double rate,
        double dt,
        auto& generator,
        auto&)
    {
        const double decay =
            std::exp(-p.mean_reversion_rate * dt);

        if (p.volatility == 0.0)
            return p.long_run_rate
                + (rate - p.long_run_rate) * decay;

        const double one_minus_decay =
            -std::expm1(-p.mean_reversion_rate * dt);

        const double sigma_squared =
            p.volatility * p.volatility;

        const double scale =
            sigma_squared * one_minus_decay /
            (4.0 * p.mean_reversion_rate);

        const double degrees =
            4.0 * p.mean_reversion_rate *
            p.long_run_rate / sigma_squared;

        const double noncentrality =
            4.0 * p.mean_reversion_rate * decay * rate /
            (sigma_squared * one_minus_decay);

        const double poisson_mean = 0.5 * noncentrality;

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

} // namespace

MonteCarloResult vasicek_payer_swaption_price_mc(
    double r,
    double expiry,
    const std::vector<double>& payment_times,
    double fixed_rate,
    double notional,
    std::size_t steps,
    std::uint64_t simulations,
    const VasicekParameters& p,
    std::uint64_t seed)
{
    validate_vasicek(p);

    auto transition = make_vasicek_transition(p);

    auto bond = [&p](double rate, double maturity)
    {
        return vasicek_zero_coupon_bond_price(
            rate, maturity, p);
    };

    return price_swaption(
        r, expiry, payment_times, fixed_rate, notional,
        steps, simulations, seed, true, false,
        transition, bond);
}

MonteCarloResult vasicek_receiver_swaption_price_mc(
    double r,
    double expiry,
    const std::vector<double>& payment_times,
    double fixed_rate,
    double notional,
    std::size_t steps,
    std::uint64_t simulations,
    const VasicekParameters& p,
    std::uint64_t seed)
{
    validate_vasicek(p);

    auto transition = make_vasicek_transition(p);

    auto bond = [&p](double rate, double maturity)
    {
        return vasicek_zero_coupon_bond_price(
            rate, maturity, p);
    };

    return price_swaption(
        r, expiry, payment_times, fixed_rate, notional,
        steps, simulations, seed, false, false,
        transition, bond);
}

MonteCarloResult cir_payer_swaption_price_mc(
    double r,
    double expiry,
    const std::vector<double>& payment_times,
    double fixed_rate,
    double notional,
    std::size_t steps,
    std::uint64_t simulations,
    const CIRParameters& p,
    std::uint64_t seed)
{
    validate_cir(r, p);

    auto transition = make_cir_transition(p);

    auto bond = [&p](double rate, double maturity)
    {
        return cir_zero_coupon_bond_price(
            rate, maturity, p);
    };

    return price_swaption(
        r, expiry, payment_times, fixed_rate, notional,
        steps, simulations, seed, true, true,
        transition, bond);
}

MonteCarloResult cir_receiver_swaption_price_mc(
    double r,
    double expiry,
    const std::vector<double>& payment_times,
    double fixed_rate,
    double notional,
    std::size_t steps,
    std::uint64_t simulations,
    const CIRParameters& p,
    std::uint64_t seed)
{
    validate_cir(r, p);

    auto transition = make_cir_transition(p);

    auto bond = [&p](double rate, double maturity)
    {
        return cir_zero_coupon_bond_price(
            rate, maturity, p);
    };

    return price_swaption(
        r, expiry, payment_times, fixed_rate, notional,
        steps, simulations, seed, false, true,
        transition, bond);
}

} // namespace quant
