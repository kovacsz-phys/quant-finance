#include "quant/bond_portfolio.hpp"

#include <cmath>
#include <stdexcept>

namespace quant {
namespace {

struct PortfolioMeasures {
    double price = 0.0;
    double duration_numerator = 0.0;
    double convexity_numerator = 0.0;
};

void validate_positions(
    const std::vector<BondPosition>& positions
)
{
    if (positions.empty()) {
        throw std::invalid_argument(
            "Portfolio must contain at least one position."
        );
    }

    for (const auto& position : positions) {
        if (!std::isfinite(position.quantity)) {
            throw std::invalid_argument(
                "Position quantity must be finite."
            );
        }

        if (position.cash_flows.empty()) {
            throw std::invalid_argument(
                "Each bond position must contain cash flows."
            );
        }
    }
}

PortfolioMeasures calculate_portfolio_measures(
    const std::vector<BondPosition>& positions,
    double yield
)
{
    validate_positions(positions);

    PortfolioMeasures measures;

    for (const auto& position : positions) {
        const double quantity = position.quantity;

        const double price =
            bond_price_from_yield(position.cash_flows, yield);

        const double duration =
            macaulay_duration(position.cash_flows, yield);

        const double convexity =
            bond_convexity(position.cash_flows, yield);

        measures.price += quantity * price;
        measures.duration_numerator +=
            quantity * price * duration;
        measures.convexity_numerator +=
            quantity * price * convexity;
    }

    if (!std::isfinite(measures.price)
        || measures.price <= 0.0
        || !std::isfinite(measures.duration_numerator)
        || !std::isfinite(measures.convexity_numerator)) {
        throw std::domain_error(
            "Portfolio value must be positive and all measures finite."
        );
    }

    return measures;
}

} // namespace

double bond_portfolio_price(
    const std::vector<BondPosition>& positions,
    double yield
)
{
    validate_positions(positions);

    double total_price = 0.0;

    for (const auto& position : positions) {
        total_price += position.quantity
            * bond_price_from_yield(position.cash_flows, yield);
    }

    if (!std::isfinite(total_price)) {
        throw std::overflow_error(
            "Portfolio price calculation overflowed."
        );
    }

    return total_price;
}

double bond_portfolio_duration(
    const std::vector<BondPosition>& positions,
    double yield
)
{
    const PortfolioMeasures measures =
        calculate_portfolio_measures(positions, yield);

    return measures.duration_numerator / measures.price;
}

double bond_portfolio_convexity(
    const std::vector<BondPosition>& positions,
    double yield
)
{
    const PortfolioMeasures measures =
        calculate_portfolio_measures(positions, yield);

    return measures.convexity_numerator / measures.price;
}

} // namespace quant
