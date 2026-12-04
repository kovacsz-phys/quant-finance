#pragma once

#include "quant/volatility_surface.hpp"

#include <cstddef>
#include <vector>

namespace quant {

class LocalVolatilitySurface
{
public:
    LocalVolatilitySurface(
        const ImpliedVolatilitySurface& implied_volatility_surface,
        double spot,
        double risk_free_rate,
        double dividend_yield = 0.0
    );

    double local_volatility_at_grid_point(
        std::size_t strike_index,
        std::size_t maturity_index
    ) const;

    double local_volatility(
        double asset_price,
        double time
    ) const;

    const std::vector<double>& strikes() const noexcept;
    const std::vector<double>& maturities() const noexcept;

    const std::vector<std::vector<double>>&
    local_volatility_grid() const noexcept;

private:
    std::vector<double> strikes_;
    std::vector<double> maturities_;
    std::vector<std::vector<double>> local_volatilities_;
};

} // namespace quant
