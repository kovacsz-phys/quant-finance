#include "quant/bond_analytics.hpp"
#include "quant/bond_portfolio.hpp"
#include "quant/bond_risk.hpp"
#include "quant/cir.hpp"
#include "quant/vasicek.hpp"

#include <iomanip>
#include <iostream>
#include <vector>

int main()
{
    const double initial_rate = 0.04;

    const quant::VasicekParameters vasicek_parameters{
        0.60, 0.05, 0.015
    };

    const quant::CIRParameters cir_parameters{
        0.70, 0.05, 0.08
    };

    const auto vasicek_pricer =
        [&](double maturity)
        {
            return quant::vasicek_zero_coupon_bond_price(
                initial_rate, maturity, vasicek_parameters);
        };

    const auto cir_pricer =
        [&](double maturity)
        {
            return quant::cir_zero_coupon_bond_price(
                initial_rate, maturity, cir_parameters);
        };

    std::cout << std::fixed << std::setprecision(6);

    std::cout << "Bond Analytics and Portfolio Risk Example\n";
    std::cout << "==========================================\n\n";

    // Compare zero-coupon yields from the two short-rate models.
    std::cout << "Zero-coupon yield curves\n";
    std::cout << "-----------------------\n";

    std::cout << std::setw(12) << "Maturity"
              << std::setw(18) << "Vasicek yield"
              << std::setw(18) << "CIR yield"
              << '\n';

    std::cout << std::string(48, '-') << '\n';

    for (double maturity : {0.5, 1.0, 2.0, 5.0, 10.0})
    {
        const double vasicek_price = vasicek_pricer(maturity);
        const double cir_price = cir_pricer(maturity);

        const double vasicek_yield =
            quant::zero_coupon_yield(maturity, vasicek_price);

        const double cir_yield =
            quant::zero_coupon_yield(maturity, cir_price);

        std::cout << std::setw(12) << maturity
                  << std::setw(18) << vasicek_yield
                  << std::setw(18) << cir_yield
                  << '\n';
    }

    // Compare continuously compounded forward rates.
    const double start_maturity = 2.0;
    const double end_maturity = 5.0;

    const double vasicek_forward = quant::forward_rate(
        start_maturity,
        end_maturity,
        vasicek_pricer(start_maturity),
        vasicek_pricer(end_maturity));

    const double cir_forward = quant::forward_rate(
        start_maturity,
        end_maturity,
        cir_pricer(start_maturity),
        cir_pricer(end_maturity));

    const double vasicek_instantaneous =
        quant::instantaneous_forward_rate(5.0, vasicek_pricer);

    const double cir_instantaneous =
        quant::instantaneous_forward_rate(5.0, cir_pricer);

    std::cout << "\nForward rates\n";
    std::cout << "-------------\n";
    std::cout << "Forward period: "
              << start_maturity << " to " << end_maturity
              << " years\n";

    std::cout << "Vasicek forward rate: "
              << vasicek_forward << '\n';

    std::cout << "CIR forward rate:     "
              << cir_forward << '\n';

    std::cout << "Vasicek instantaneous forward at 5 years: "
              << vasicek_instantaneous << '\n';

    std::cout << "CIR instantaneous forward at 5 years:     "
              << cir_instantaneous << "\n\n";

    // Construct two illustrative bonds with annual cash flows.
    const std::vector<quant::BondCashFlow> bond_a{
        {1.0, 5.0},
        {2.0, 5.0},
        {3.0, 5.0},
        {4.0, 5.0},
        {5.0, 105.0}
    };

    const std::vector<quant::BondCashFlow> bond_b{
        {2.0, 4.0},
        {4.0, 4.0},
        {6.0, 104.0}
    };

    const double yield = 0.04;

    std::cout << "Individual bond analytics\n";
    std::cout << "-------------------------\n";

    for (const auto& [name, cash_flows] :
         std::vector<std::pair<const char*, std::vector<quant::BondCashFlow>>>{
             {"Bond A", bond_a},
             {"Bond B", bond_b}
         })
    {
        std::cout << name << '\n';
        std::cout << "  Price:              "
                  << quant::bond_price_from_yield(cash_flows, yield)
                  << '\n';
        std::cout << "  Macaulay duration:  "
                  << quant::macaulay_duration(cash_flows, yield)
                  << " years\n";
        std::cout << "  Modified duration:  "
                  << quant::modified_duration(cash_flows, yield)
                  << " years\n";
        std::cout << "  Convexity:          "
                  << quant::bond_convexity(cash_flows, yield)
                  << "\n\n";
    }

    // Build a portfolio containing two long bond positions.
    const std::vector<quant::BondPosition> portfolio{
        {bond_a, 10.0},
        {bond_b, 5.0}
    };

    std::cout << "Bond portfolio analytics\n";
    std::cout << "------------------------\n";
    std::cout << "Common continuously compounded yield: "
              << yield << '\n';

    std::cout << "Portfolio market value: "
              << quant::bond_portfolio_price(portfolio, yield)
              << '\n';

    std::cout << "Portfolio duration:     "
              << quant::bond_portfolio_duration(portfolio, yield)
              << " years\n";

    std::cout << "Portfolio convexity:     "
              << quant::bond_portfolio_convexity(portfolio, yield)
              << '\n';

    return 0;
}
