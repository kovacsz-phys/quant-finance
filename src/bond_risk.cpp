#include "quant/bond_risk.hpp"

#include <cmath>
#include <stdexcept>

namespace quant {
namespace {

void validate_cash_flows(
    const std::vector<BondCashFlow>& cash_flows
)
{
    if (cash_flows.empty()) {
        throw std::invalid_argument(
            "Bond must contain at least one cash flow."
        );
    }

    for (const auto& cash_flow : cash_flows) {
        if (!std::isfinite(cash_flow.time)
            || cash_flow.time < 0.0) {
            throw std::invalid_argument(
                "Cash-flow times must be finite and non-negative."
            );
        }

        if (!std::isfinite(cash_flow.amount)
            || cash_flow.amount < 0.0) {
            throw std::invalid_argument(
                "Cash-flow amounts must be finite and non-negative."
            );
        }
    }
}

void validate_yield(double yield)
{
    if (!std::isfinite(yield)) {
        throw std::invalid_argument(
            "Yield must be finite."
        );
    }
}

struct BondMeasures {
    double price = 0.0;
    double weighted_time = 0.0;
    double weighted_time_squared = 0.0;
};

BondMeasures calculate_measures(
    const std::vector<BondCashFlow>& cash_flows,
    double yield
)
{
    validate_cash_flows(cash_flows);
    validate_yield(yield);

    BondMeasures measures;

    for (const auto& cash_flow : cash_flows) {
        const double present_value =
            cash_flow.amount * std::exp(-yield * cash_flow.time);

        measures.price += present_value;
        measures.weighted_time +=
            cash_flow.time * present_value;
        measures.weighted_time_squared +=
            cash_flow.time * cash_flow.time * present_value;
    }

    if (!std::isfinite(measures.price)
        || measures.price <= 0.0
        || !std::isfinite(measures.weighted_time)
        || !std::isfinite(measures.weighted_time_squared)) {
        throw std::overflow_error(
            "Bond measure calculation produced an invalid result."
        );
    }

    return measures;
}

} // namespace

double bond_price_from_yield(
    const std::vector<BondCashFlow>& cash_flows,
    double yield
)
{
    return calculate_measures(cash_flows, yield).price;
}

double macaulay_duration(
    const std::vector<BondCashFlow>& cash_flows,
    double yield
)
{
    const BondMeasures measures =
        calculate_measures(cash_flows, yield);

    return measures.weighted_time / measures.price;
}

double modified_duration(
    const std::vector<BondCashFlow>& cash_flows,
    double yield
)
{
    return macaulay_duration(cash_flows, yield);
}

double bond_convexity(
    const std::vector<BondCashFlow>& cash_flows,
    double yield
)
{
    const BondMeasures measures =
        calculate_measures(cash_flows, yield);

    return measures.weighted_time_squared / measures.price;
}

} // namespace quant
