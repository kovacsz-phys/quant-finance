#pragma once

#include "quant/swaption_volatility_curve_vomma.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

namespace quant {

struct SwaptionVolatilityCurveCrossUltimaOptions {
    double volatility_bump_size = 1.0e-3;
};

struct SwaptionVolatilityCurveCrossUltimaComponent {
    // Canonical indices: i <= j <= k.
    std::size_t i;
    std::size_t j;
    std::size_t k;

    // Normalized third-order sensitivity.
    double value;
};

struct SwaptionVolatilityCurveCrossUltimaSparseResult {
    double price;

    // Normalized third derivative for a simultaneous parallel shift.
    double parallel_ultima;

    // Only unique nonzero components are stored.
    // Indices follow the original volatility-curve input order.
    std::vector<SwaptionVolatilityCurveCrossUltimaComponent>
        components;

    // Retrieves any tensor entry, including symmetric permutations.
    // Returns zero for components not explicitly stored.
    double get(std::size_t i, std::size_t j, std::size_t k) const
    {
        std::array<std::size_t, 3> indices{i, j, k};
        std::sort(indices.begin(), indices.end());

        for (const auto& component : components) {
            if (component.i == indices[0] &&
                component.j == indices[1] &&
                component.k == indices[2]) {
                return component.value;
            }
        }

        return 0.0;
    }
};

struct SwaptionVolatilityCurveCrossUltimaResult {
    double price;

    double parallel_ultima;

    // Full symmetric tensor in original input-node order.
    std::vector<std::vector<std::vector<double>>> cross_ultimas;
};

SwaptionVolatilityCurveCrossUltimaSparseResult
swaption_volatility_curve_cross_ultima_sparse(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& volatility_curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionVolatilityCurveCrossUltimaOptions& options = {});

SwaptionVolatilityCurveCrossUltimaResult
swaption_volatility_curve_cross_ultima(
    const ZeroCouponYieldCurve& yield_curve,
    const SwaptionVolatilityCurve& volatility_curve,
    const SwaptionCurveRiskQuote& quote,
    const SwaptionVolatilityCurveCrossUltimaOptions& options = {});

} // namespace quant
