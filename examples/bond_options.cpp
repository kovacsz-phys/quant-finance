#include "quant/bond_options.hpp"

#include <iomanip>
#include <iostream>

int main()
{
    using namespace quant;

    const double initial_rate = 0.04;
    const double expiry = 1.0;
    const double maturity = 5.0;
    const double strike = 0.80;

    const VasicekParameters vasicek{0.15, 0.05, 0.02};
    const CIRParameters cir{0.6, 0.05, 0.12};

    std::cout << std::fixed << std::setprecision(10);
    std::cout << "European Zero-Coupon Bond Options\n";
    std::cout << "=================================\n\n";

    std::cout << "Initial short rate: " << initial_rate << '\n';
    std::cout << "Option expiry:      " << expiry << '\n';
    std::cout << "Bond maturity:      " << maturity << '\n';
    std::cout << "Strike:             " << strike << "\n\n";

    std::cout << "Vasicek model\n";
    std::cout << "Call: "
              << vasicek_zero_coupon_bond_call_price(
                     initial_rate, expiry, maturity, strike, vasicek)
              << '\n';
    std::cout << "Put:  "
              << vasicek_zero_coupon_bond_put_price(
                     initial_rate, expiry, maturity, strike, vasicek)
              << "\n\n";

    std::cout << "CIR model\n";
    std::cout << "Call: "
              << cir_zero_coupon_bond_call_price(
                     initial_rate, expiry, maturity, strike, cir)
              << '\n';
    std::cout << "Put:  "
              << cir_zero_coupon_bond_put_price(
                     initial_rate, expiry, maturity, strike, cir)
              << '\n';

    return 0;
}
