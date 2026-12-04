#pragma once

#include <vector>

namespace quant {

class ImpliedVolatilitySurface
{
public:
    ImpliedVolatilitySurface(
        std::vector<double> strikes,
        std::vector<double> maturities,
        std::vector<std::vector<double>> implied_volatilities
    );

    double interpolate(
        double strike,
        double maturity
    ) const;

    const std::vector<double>& strikes() const noexcept;
    const std::vector<double>& maturities() const noexcept;

private:
    std::vector<double> strikes_;
    std::vector<double> maturities_;
    std::vector<std::vector<double>> implied_volatilities_;
};

} // namespace quant
