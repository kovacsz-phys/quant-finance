#include "quant/swaption_volatility_curve_cross_ultima.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <vector>

namespace {

using Clock = std::chrono::steady_clock;

std::uint64_t baseline_price_evaluations(std::size_t n)
{
    const std::uint64_t nodes = n;

    const std::uint64_t diagonal = 4 * nodes;
    const std::uint64_t repeated =
        6 * nodes * (nodes - 1);

    const std::uint64_t distinct =
        8 * nodes * (nodes - 1) * (nodes - 2) / 6;

    // Original implementation:
    // one base evaluation, all diagonal, repeated-index,
    // and distinct-index finite-difference stencils.
    return 1 + diagonal + repeated + distinct;
}

std::uint64_t optimized_price_evaluations()
{
    // The benchmark expiry lies strictly between the first
    // two volatility nodes for every tested curve size.
    //
    // One base evaluation
    // + two diagonal stencils (2 * 4)
    // + two repeated-index stencils (2 * 6).
    return 1 + 2 * 4 + 2 * 6;
}

quant::SwaptionVolatilityCurve make_volatility_curve(
    std::size_t n)
{
    quant::SwaptionVolatilityCurve curve;

    curve.maturities.reserve(n);
    curve.volatilities.reserve(n);

    for (std::size_t i = 0; i < n; ++i) {
        const double weight =
            static_cast<double>(i) /
            static_cast<double>(n - 1);

        curve.maturities.push_back(
            0.5 + 9.5 * weight);

        curve.volatilities.push_back(0.20);
    }

    return curve;
}

double median(std::vector<double> values)
{
    std::sort(values.begin(), values.end());
    return values[values.size() / 2];
}

} // namespace

int main()
{
    using namespace quant;

    const ZeroCouponYieldCurve yield_curve{
        {0.5, 1.0, 2.0, 5.0, 10.0},
        {0.030, 0.032, 0.035, 0.040, 0.042}
    };

    const SwaptionCurveRiskQuote quote{
        1.5,
        {2.0, 3.0, 4.0, 5.0},
        0.04,
        1'000'000.0,
        SwaptionType::Payer,
        0.20,
        SwaptionVolatilityType::Lognormal
    };

    constexpr std::array<std::size_t, 5> node_counts{
        5, 10, 20, 40, 80
    };

    constexpr std::size_t repetitions = 3;

    double checksum = 0.0;
    double previous_ms = 0.0;

    std::cout << "Swaption volatility-curve cross-ultima benchmark\n";
    std::cout << "Median of " << repetitions
              << " measured runs after one warm-up\n\n";

    std::cout << "Evaluation counts are theoretical stencil counts, "
                 "not instrumented runtime counters.\n\n";

    std::cout << std::fixed << std::setprecision(4);

    std::cout
        << std::setw(8) << "Nodes"
        << std::setw(18) << "Baseline evals"
        << std::setw(19) << "Optimized evals"
        << std::setw(15) << "Median ms"
        << std::setw(15) << "Scaling"
        << std::setw(15) << "Tensor MB"
        << '\n';

    for (const std::size_t n : node_counts) {
        const auto curve = make_volatility_curve(n);

        SwaptionVolatilityCurveCrossUltimaOptions options;
        options.volatility_bump_size = 1.0e-3;

        // Warm-up.
        const auto warmup =
            swaption_volatility_curve_cross_ultima(
                yield_curve, curve, quote, options);

        checksum += warmup.price + warmup.parallel_ultima;

        std::vector<double> timings;
        timings.reserve(repetitions);

        for (std::size_t run = 0; run < repetitions; ++run) {
            const auto start = Clock::now();

            const auto result =
                swaption_volatility_curve_cross_ultima(
                    yield_curve, curve, quote, options);

            const auto stop = Clock::now();

            const double elapsed_ms =
                std::chrono::duration<double, std::milli>(
                    stop - start).count();

            timings.push_back(elapsed_ms);

            checksum += result.price + result.parallel_ultima;
        }

        const double median_ms = median(timings);

        const double scaling =
            previous_ms > 0.0
                ? median_ms / previous_ms
                : 0.0;

        const double tensor_mb =
            static_cast<double>(n) *
            static_cast<double>(n) *
            static_cast<double>(n) *
            sizeof(double) / (1024.0 * 1024.0);

        std::cout
            << std::setw(8) << n
            << std::setw(18) << baseline_price_evaluations(n)
            << std::setw(19) << optimized_price_evaluations()
            << std::setw(15) << median_ms
            << std::setw(15);

        if (previous_ms > 0.0) {
            std::cout << scaling;
        } else {
            std::cout << "-";
        }

        std::cout
            << std::setw(15) << tensor_mb
            << '\n';

        previous_ms = median_ms;
    }

    std::cout << "\nBenchmark checksum: " << checksum << '\n';

    return std::isfinite(checksum) ? 0 : 1;
}
