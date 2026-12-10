#pragma once

#include "quant/cir.hpp"
#include "quant/vasicek.hpp"

#include <vector>

namespace quant {

// European options on coupon-bearing bonds using
// Jamshidian's decomposition.

double vasicek_coupon_bond_call_price(
    double initial_rate,
    double option_expiry,
    const std::vector<double>& payment_times,
    const std::vector<double>& cash_flows,
    double strike,
    const VasicekParameters& parameters);

double vasicek_coupon_bond_put_price(
    double initial_rate,
    double option_expiry,
    const std::vector<double>& payment_times,
    const std::vector<double>& cash_flows,
    double strike,
    const VasicekParameters& parameters);

double cir_coupon_bond_call_price(
    double initial_rate,
    double option_expiry,
    const std::vector<double>& payment_times,
    const std::vector<double>& cash_flows,
    double strike,
    const CIRParameters& parameters);

double cir_coupon_bond_put_price(
    double initial_rate,
    double option_expiry,
    const std::vector<double>& payment_times,
    const std::vector<double>& cash_flows,
    double strike,
    const CIRParameters& parameters);

} // namespace quant
