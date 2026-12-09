#pragma once

#include "quant/cir.hpp"
#include "quant/monte_carlo.hpp"
#include "quant/vasicek.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace quant {

MonteCarloResult vasicek_caplet_price_mc(
    double initial_rate, double reset_time, double payment_time,
    double strike, double notional, std::size_t steps,
    std::uint64_t simulations, const VasicekParameters& parameters,
    std::uint64_t seed = 42);

MonteCarloResult vasicek_floorlet_price_mc(
    double initial_rate, double reset_time, double payment_time,
    double strike, double notional, std::size_t steps,
    std::uint64_t simulations, const VasicekParameters& parameters,
    std::uint64_t seed = 42);

MonteCarloResult cir_caplet_price_mc(
    double initial_rate, double reset_time, double payment_time,
    double strike, double notional, std::size_t steps,
    std::uint64_t simulations, const CIRParameters& parameters,
    std::uint64_t seed = 42);

MonteCarloResult cir_floorlet_price_mc(
    double initial_rate, double reset_time, double payment_time,
    double strike, double notional, std::size_t steps,
    std::uint64_t simulations, const CIRParameters& parameters,
    std::uint64_t seed = 42);

// European payer swaption under the Vasicek model.
MonteCarloResult vasicek_payer_swaption_price_mc(
    double initial_rate, double expiry,
    const std::vector<double>& payment_times,
    double fixed_rate, double notional, std::size_t steps,
    std::uint64_t simulations, const VasicekParameters& parameters,
    std::uint64_t seed = 42);

// European receiver swaption under the Vasicek model.
MonteCarloResult vasicek_receiver_swaption_price_mc(
    double initial_rate, double expiry,
    const std::vector<double>& payment_times,
    double fixed_rate, double notional, std::size_t steps,
    std::uint64_t simulations, const VasicekParameters& parameters,
    std::uint64_t seed = 42);

// European payer swaption under the CIR model.
MonteCarloResult cir_payer_swaption_price_mc(
    double initial_rate, double expiry,
    const std::vector<double>& payment_times,
    double fixed_rate, double notional, std::size_t steps,
    std::uint64_t simulations, const CIRParameters& parameters,
    std::uint64_t seed = 42);

// European receiver swaption under the CIR model.
MonteCarloResult cir_receiver_swaption_price_mc(
    double initial_rate, double expiry,
    const std::vector<double>& payment_times,
    double fixed_rate, double notional, std::size_t steps,
    std::uint64_t simulations, const CIRParameters& parameters,
    std::uint64_t seed = 42);

// Bermudan payer swaption under the Vasicek model.
MonteCarloResult vasicek_bermudan_payer_swaption_price_mc(
    double initial_rate,
    const std::vector<double>& exercise_times,
    const std::vector<double>& payment_times,
    double fixed_rate,
    double notional,
    std::size_t steps,
    std::uint64_t simulations,
    const VasicekParameters& parameters,
    std::uint64_t seed = 42);

// Bermudan receiver swaption under the Vasicek model.
MonteCarloResult vasicek_bermudan_receiver_swaption_price_mc(
    double initial_rate,
    const std::vector<double>& exercise_times,
    const std::vector<double>& payment_times,
    double fixed_rate,
    double notional,
    std::size_t steps,
    std::uint64_t simulations,
    const VasicekParameters& parameters,
    std::uint64_t seed = 42);

// Bermudan payer swaption under the CIR model.
MonteCarloResult cir_bermudan_payer_swaption_price_mc(
    double initial_rate,
    const std::vector<double>& exercise_times,
    const std::vector<double>& payment_times,
    double fixed_rate,
    double notional,
    std::size_t steps,
    std::uint64_t simulations,
    const CIRParameters& parameters,
    std::uint64_t seed = 42);

// Bermudan receiver swaption under the CIR model.
MonteCarloResult cir_bermudan_receiver_swaption_price_mc(
    double initial_rate,
    const std::vector<double>& exercise_times,
    const std::vector<double>& payment_times,
    double fixed_rate,
    double notional,
    std::size_t steps,
    std::uint64_t simulations,
    const CIRParameters& parameters,
    std::uint64_t seed = 42);

} // namespace quant