#include "quant/coupon_bond_options.hpp"

#include <iomanip>
#include <iostream>
#include <vector>

int main()
{
    using namespace quant;

    const double initial_rate = 0.04;
    const double expiry = 1.0;
    const double strike = 100.0;

    const std::vector<double> payment_times{2.0, 3.0, 4.0, 5.0};
    const std::vector<double> cash_flows{5.0, 5.0, 5.0, 105.0};

    const VasicekParameters vasicek{0.15, 0.05, 0.02};
    const CIRParameters cir{0.6, 0.05, 0.12};

    std::cout << std::fixed << std::setprecision(10);
    std::cout << "European Coupon-Bond Options\n";
    std::cout << "============================\n\n";

    std::cout << "Initial short rate: " << initial_rate << '\n';
    std::cout << "Option expiry:      " << expiry << '\n';
    std::cout << "Bond strike:        " << strike << '\n';

    std::cout << "Payment dates:      ";
    for (double time : payment_times)
        std::cout << time << " ";
    std::cout << "\nCash flows:         ";
    for (double cash_flow : cash_flows)
        std::cout << cash_flow << " ";
    std::cout << "\n\n";

    std::cout << "Vasicek model\n";
    std::cout << "Call: "
              << vasicek_coupon_bond_call_price(
                     initial_rate, expiry, payment_times,
                     cash_flows, strike, vasicek)
              << '\n';
    std::cout << "Put:  "
              << vasicek_coupon_bond_put_price(
                     initial_rate, expiry, payment_times,
                     cash_flows, strike, vasicek)
              << "\n\n";

    std::cout << "CIR model\n";
    std::cout << "Call: "
              << cir_coupon_bond_call_price(
                     initial_rate, expiry, payment_times,
                     cash_flows, strike, cir)
              << '\n';
    std::cout << "Put:  "
              << cir_coupon_bond_put_price(
                     initial_rate, expiry, payment_times,
                     cash_flows, strike, cir)
              << '\n';

    return 0;
}
