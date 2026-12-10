#pragma once

#include "quant/cir.hpp"
#include "quant/vasicek.hpp"

namespace quant {

double vasicek_zero_coupon_bond_call_price(
    double initial_rate, double option_expiry,
    double bond_maturity, double strike,
    const VasicekParameters& parameters);

double vasicek_zero_coupon_bond_put_price(
    double initial_rate, double option_expiry,
    double bond_maturity, double strike,
    const VasicekParameters& parameters);

double cir_zero_coupon_bond_call_price(
    double initial_rate, double option_expiry,
    double bond_maturity, double strike,
    const CIRParameters& parameters);

double cir_zero_coupon_bond_put_price(
    double initial_rate, double option_expiry,
    double bond_maturity, double strike,
    const CIRParameters& parameters);

} // namespace quant
