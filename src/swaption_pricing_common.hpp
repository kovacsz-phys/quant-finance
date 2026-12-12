#pragma once

#include "quant/coupon_bond_options.hpp"
#include "quant/interest_rate_derivative_calibration.hpp"

#include <vector>

namespace quant::detail {

inline std::vector<double> make_swaption_cash_flows(
    const SwaptionMarketQuote& quote)
{
    std::vector<double> cash_flows(quote.payment_times.size());

    double previous_time = quote.expiry;

    for (std::size_t i = 0; i < quote.payment_times.size(); ++i)
    {
        const double accrual =
            quote.payment_times[i] - previous_time;

        cash_flows[i] =
            quote.notional * quote.fixed_rate * accrual;

        if (i + 1 == quote.payment_times.size())
            cash_flows[i] += quote.notional;

        previous_time = quote.payment_times[i];
    }

    return cash_flows;
}

inline double price_vasicek_swaption(
    double initial_rate,
    const SwaptionMarketQuote& quote,
    const VasicekParameters& parameters)
{
    const auto cash_flows = make_swaption_cash_flows(quote);

    if (quote.type == SwaptionType::Payer)
    {
        return vasicek_coupon_bond_put_price(
            initial_rate,
            quote.expiry,
            quote.payment_times,
            cash_flows,
            quote.notional,
            parameters);
    }

    return vasicek_coupon_bond_call_price(
        initial_rate,
        quote.expiry,
        quote.payment_times,
        cash_flows,
        quote.notional,
        parameters);
}

inline double price_cir_swaption(
    double initial_rate,
    const SwaptionMarketQuote& quote,
    const CIRParameters& parameters)
{
    const auto cash_flows = make_swaption_cash_flows(quote);

    if (quote.type == SwaptionType::Payer)
    {
        return cir_coupon_bond_put_price(
            initial_rate,
            quote.expiry,
            quote.payment_times,
            cash_flows,
            quote.notional,
            parameters);
    }

    return cir_coupon_bond_call_price(
        initial_rate,
        quote.expiry,
        quote.payment_times,
        cash_flows,
        quote.notional,
        parameters);
}

} // namespace quant::detail
