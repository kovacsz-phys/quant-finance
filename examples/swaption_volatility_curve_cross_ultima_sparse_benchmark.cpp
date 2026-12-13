#include "quant/swaption_volatility_curve_cross_ultima.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <vector>

namespace {

using Clock = std::chrono::steady_clock;

quant::SwaptionVolatilityCurve make_volatility_curve(std::size_t n)
{
    quant::SwaptionVolatilityCurve curve;

    curve.maturities.reserve(n);
    curve.volatilities.reserve(n);

    for (std::size_t i = 0; i < n; ++i) {
        const double maturity =
            i == 0
                ? 0.5
                : 2.0 + 8.0 *
                    static_cast<double>(i - 1) /
                    static_cast<double>(n - 2);

        curve.maturities.push_back(maturity);
        curve.volatilities.push_back(0.20);
    }

    return curve;
}

double median(std::vector<double> values)
{
    std::sort(values.begin(), values.end());
    return values[values.size() / 2];
}

double elapsed_ms(Clock::time_point start, Clock::time_point stop)
{
    return std::chrono::duration<double, std::milli>(
        stop - start).count();
}

std::size_t dense_storage_bytes(std::size_t n)
{
    // Numerical payload plus storage for the nested vector elements.
    return n * n * n * sizeof(double)
        + n * n * sizeof(std::vector<double>)
        + n * sizeof(std::vector<std::vector<double>>);
}

std::size_t sparse_storage_bytes(
    const quant::SwaptionVolatilityCurveCrossUltimaSparseResult& result)
{
    // Component-vector allocation; excludes the result object and allocator
    // bookkeeping. Capacity, rather than size, reflects allocated storage.
    return result.components.capacity()
        * sizeof(quant::SwaptionVolatilityCurveCrossUltimaComponent);
}

bool results_agree(
    const quant::SwaptionVolatilityCurveCrossUltimaResult& dense,
    const quant::SwaptionVolatilityCurveCrossUltimaSparseResult& sparse,
    std::size_t n)
{
    constexpr double tolerance = 1.0e-11;

    if (std::abs(dense.price - sparse.price) > tolerance ||
        std::abs(dense.parallel_ultima - sparse.parallel_ultima) >
            tolerance) {
        return false;
    }

    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            for (std::size_t k = 0; k < n; ++k) {
                if (std::abs(
                        dense.cross_ultimas[i][j][k] -
                        sparse.get(i, j, k)) > tolerance) {
                    return false;
                }
            }
        }
    }

    return true;
}

} // namespace

int main()
{
    using namespace quant;

    const ZeroCouponYieldCurve yield_curve{
        {0.5, 1.0, 2.0, 5.0, 10.0},
        {0.030, 0.032, 0.035, 0.040, 0.042}
    };

    const SwaptionCurveRiskQuote base_quote{
        1.5,
        {2.0, 3.0, 4.0, 5.0},
        0.04,
        1'000'000.0,
        SwaptionType::Payer,
        0.20,
        SwaptionVolatilityType::Lognormal
    };

    struct Scenario {
        const char* name;
        SwaptionCurveRiskQuote quote;
    };

    auto exact_node_quote = base_quote;
    exact_node_quote.expiry = 2.0;
    exact_node_quote.payment_times = {3.0, 4.0, 5.0, 6.0};

    auto flat_extrapolation_quote = base_quote;
    flat_extrapolation_quote.expiry = 12.0;
    flat_extrapolation_quote.payment_times = {13.0, 14.0, 15.0, 16.0};

    const std::array<Scenario, 3> scenarios{{
        {"Interior interpolation", base_quote},
        {"Exact volatility node", exact_node_quote},
        {"Flat extrapolation", flat_extrapolation_quote}
    }};

    constexpr std::array<std::size_t, 7> node_counts{
        5, 10, 20, 40, 80, 120, 160
    };

    constexpr std::size_t repetitions = 5;

    SwaptionVolatilityCurveCrossUltimaOptions options;
    options.volatility_bump_size = 1.0e-3;

    double checksum = 0.0;

    std::cout << "Sparse versus dense swaption cross-ultima benchmark\n";
    std::cout << "Median of " << repetitions
              << " measured runs after one warm-up\n";
    std::cout << "Memory estimates exclude allocator bookkeeping.\n\n";

    std::cout << std::fixed << std::setprecision(5);

    for (const auto& scenario : scenarios) {
        std::cout << "\n=== " << scenario.name << " ===\n";
        std::cout << "Expiry: " << scenario.quote.expiry << '\n';

        std::cout
            << std::setw(8) << "Nodes"
            << std::setw(13) << "Components"
            << std::setw(15) << "Sparse ms"
            << std::setw(15) << "Dense ms"
            << std::setw(13) << "Speedup"
            << std::setw(16) << "Sparse bytes"
            << std::setw(16) << "Dense bytes"
            << '\n';

        for (const std::size_t n : node_counts) {
            const auto curve = make_volatility_curve(n);

            const auto sparse_warmup =
                swaption_volatility_curve_cross_ultima_sparse(
                    yield_curve, curve, scenario.quote, options);

            const auto dense_warmup =
                swaption_volatility_curve_cross_ultima(
                    yield_curve, curve, scenario.quote, options);

            if (!results_agree(dense_warmup, sparse_warmup, n)) {
                std::cerr << "Numerical mismatch during warm-up: "
                          << scenario.name << ", " << n << " nodes.\n";
                return 1;
            }

            checksum += sparse_warmup.price
                + sparse_warmup.parallel_ultima
                + dense_warmup.price
                + dense_warmup.parallel_ultima;

            std::vector<double> sparse_timings;
            std::vector<double> dense_timings;

            sparse_timings.reserve(repetitions);
            dense_timings.reserve(repetitions);

            for (std::size_t run = 0; run < repetitions; ++run) {
                auto start = Clock::now();

                const auto sparse =
                    swaption_volatility_curve_cross_ultima_sparse(
                        yield_curve, curve, scenario.quote, options);

                auto stop = Clock::now();
                sparse_timings.push_back(elapsed_ms(start, stop));

                start = Clock::now();

                const auto dense =
                    swaption_volatility_curve_cross_ultima(
                        yield_curve, curve, scenario.quote, options);

                stop = Clock::now();
                dense_timings.push_back(elapsed_ms(start, stop));

                if (!results_agree(dense, sparse, n)) {
                    std::cerr << "Numerical mismatch: "
                              << scenario.name << ", "
                              << n << " nodes.\n";
                    return 1;
                }

                checksum += sparse.price + sparse.parallel_ultima
                    + dense.price + dense.parallel_ultima;
            }

            const double sparse_ms = median(sparse_timings);
            const double dense_ms = median(dense_timings);

            const double speedup =
                sparse_ms > 0.0 ? dense_ms / sparse_ms : 0.0;

            const auto sparse_result =
                swaption_volatility_curve_cross_ultima_sparse(
                    yield_curve, curve, scenario.quote, options);

            std::cout
                << std::setw(8) << n
                << std::setw(13) << sparse_result.components.size()
                << std::setw(15) << sparse_ms
                << std::setw(15) << dense_ms
                << std::setw(13) << speedup
                << std::setw(16) << sparse_storage_bytes(sparse_result)
                << std::setw(16) << dense_storage_bytes(n)
                << '\n';
        }
    }

    std::cout << "\nBenchmark checksum: " << checksum << '\n';

    return std::isfinite(checksum) ? 0 : 1;
}
