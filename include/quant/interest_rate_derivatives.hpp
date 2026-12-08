#pragma once

#include "quant/cir.hpp"
#include "quant/monte_carlo.hpp"
#include "quant/vasicek.hpp"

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

}