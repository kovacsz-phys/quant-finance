cmake_minimum_required(VERSION 3.20)

project(QuantFinance
    VERSION 1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Quantitative finance library
add_library(quant_finance
    src/black_scholes.cpp
    src/greeks.cpp
    src/implied_volatility.cpp
    src/binomial.cpp
    src/binomial_direct.cpp
    src/monte_carlo.cpp
    src/gbm.cpp
    src/heston.cpp
    src/heston_monte_carlo.cpp
    src/heston_analytical.cpp
    src/asian.cpp
    src/barrier.cpp
    src/finite_difference.cpp
    src/volatility_surface.cpp
    src/local_volatility.cpp
    src/local_volatility_monte_carlo.cpp
    src/sabr.cpp
    src/sabr_implied_volatility.cpp
    src/sabr_calibration.cpp
    src/vasicek.cpp
    src/cir.cpp
    src/interest_rate_calibration.cpp
    src/interest_rate_derivative_calibration.cpp
    src/interest_rate_derivative_risk.cpp
    src/swaption_curve_risk.cpp
    src/swaption_curve_duration.cpp
    src/swaption_curve_convexity.cpp
    src/swaption_curve_cross_gamma.cpp
    src/swaption_curve_cross_vanna.cpp
    src/swaption_volatility_vomma.cpp
    src/swaption_volatility_curve_vomma.cpp
    src/swaption_volatility_curve_ultima.cpp
    src/swaption_volatility_curve_color.cpp
    src/swaption_volatility_curve_speed.cpp
    src/swaption_volatility_curve_jerk.cpp
    src/swaption_volatility_curve_cross_vomma.cpp
    src/swaption_volatility_curve_cross_ultima.cpp
    src/bond_analytics.cpp
    src/bond_risk.cpp
    src/interest_rate_derivatives.cpp
    src/swaptions.cpp
    src/bermudan_swaptions.cpp
    src/bond_portfolio.cpp
    src/bond_options.cpp
    src/cir_bond_options.cpp
    src/coupon_bond_options.cpp
)

target_include_directories(quant_finance
    PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)

# Example application
add_executable(option_pricing
    src/main.cpp
)

target_link_libraries(option_pricing
    PRIVATE quant_finance
)

# CRR binomial convergence analysis
add_executable(binomial_convergence
    examples/binomial_convergence.cpp
)

target_link_libraries(binomial_convergence
    PRIVATE quant_finance
)

# CRR binomial performance benchmark
add_executable(binomial_benchmark
    examples/binomial_benchmark.cpp
)

target_link_libraries(binomial_benchmark
    PRIVATE quant_finance
)

# Direct vs. backward-induction performance comparison
add_executable(binomial_comparison
    examples/binomial_comparison.cpp
)

target_link_libraries(binomial_comparison
    PRIVATE quant_finance
)

# Monte Carlo convergence analysis
add_executable(monte_carlo_convergence
    examples/monte_carlo_convergence.cpp
)

target_link_libraries(monte_carlo_convergence
    PRIVATE quant_finance
)

# Heston stochastic-volatility convergence analysis
add_executable(heston_convergence
    examples/heston_convergence.cpp
)

target_link_libraries(heston_convergence
    PRIVATE quant_finance
)

# SABR volatility smile calibration example
add_executable(sabr_calibration
    examples/sabr_calibration.cpp
)

target_link_libraries(sabr_calibration
    PRIVATE quant_finance
)

# Monte Carlo variance reduction experiment
add_executable(monte_carlo_variance_reduction
    examples/monte_carlo_variance_reduction.cpp
)

target_link_libraries(monte_carlo_variance_reduction
    PRIVATE quant_finance
)

# Monte Carlo estimator comparison
add_executable(monte_carlo_comparison
    examples/monte_carlo_comparison.cpp
)

target_link_libraries(monte_carlo_comparison
    PRIVATE quant_finance
)

# GBM statistical validation
add_executable(gbm_statistics
    examples/gbm_statistics.cpp
)

target_link_libraries(gbm_statistics
    PRIVATE quant_finance
)

# Asian option comparison
add_executable(asian_comparison
    examples/asian_comparison.cpp
)

target_link_libraries(asian_comparison
    PRIVATE quant_finance
)

# Asian option control variate comparison
add_executable(asian_control_variate
    examples/asian_control_variate.cpp
)

target_link_libraries(asian_control_variate
    PRIVATE quant_finance
)

# Finite-difference convergence analysis
add_executable(finite_difference_convergence
    examples/finite_difference_convergence.cpp
)

target_link_libraries(finite_difference_convergence
    PRIVATE quant_finance
)

# American finite-difference convergence analysis
add_executable(american_finite_difference
    examples/american_finite_difference.cpp
)

target_link_libraries(american_finite_difference
    PRIVATE quant_finance
)

# Bond yield curves, duration, convexity, and portfolio risk
add_executable(bond_analytics
    examples/bond_analytics.cpp
)

target_link_libraries(bond_analytics
    PRIVATE quant_finance
)

# Calibration of Vasicek and CIR interest rate models
add_executable(interest_rate_calibration
    examples/interest_rate_calibration.cpp
)

target_link_libraries(interest_rate_calibration
    PRIVATE quant_finance
)

add_executable(interest_rate_derivatives
    examples/interest_rate_derivatives.cpp
)

target_link_libraries(interest_rate_derivatives
    PRIVATE quant_finance
)

add_executable(interest_rate_derivative_risk
    examples/interest_rate_derivative_risk.cpp
)

target_link_libraries(interest_rate_derivative_risk
    PRIVATE quant_finance
)

# Monte Carlo validation of analytical zero-coupon bond prices
add_executable(zero_coupon_mc_validation
    examples/zero_coupon_mc_validation.cpp
)

target_link_libraries(zero_coupon_mc_validation
    PRIVATE quant_finance
)

add_executable(swaptions
    examples/swaptions.cpp
)

target_link_libraries(swaptions
    PRIVATE quant_finance
)

add_executable(bermudan_swaptions
    examples/bermudan_swaptions.cpp
)

target_link_libraries(bermudan_swaptions
    PRIVATE quant_finance
)

# Swaption yield-curve risk analytics
add_executable(swaption_curve_risk
    examples/swaption_curve_risk.cpp
)

target_link_libraries(swaption_curve_risk
    PRIVATE quant_finance
)

# Swaption effective-duration analytics
add_executable(swaption_curve_duration
    examples/swaption_curve_duration.cpp
)

target_link_libraries(swaption_curve_duration
    PRIVATE quant_finance
)

# Swaption effective-convexity analytics
add_executable(swaption_curve_convexity
    examples/swaption_curve_convexity.cpp
)

target_link_libraries(swaption_curve_convexity
    PRIVATE quant_finance
)

# Swaption curve cross-gamma analytics
add_executable(swaption_curve_cross_gamma
    examples/swaption_curve_cross_gamma.cpp
)

target_link_libraries(swaption_curve_cross_gamma
    PRIVATE quant_finance
)

# Swaption curve cross-vanna analytics
add_executable(swaption_curve_cross_vanna
    examples/swaption_curve_cross_vanna.cpp
)

target_link_libraries(swaption_curve_cross_vanna
    PRIVATE quant_finance
)

# Swaption volatility vomma analytics
add_executable(swaption_volatility_vomma
    examples/swaption_volatility_vomma.cpp
)

target_link_libraries(swaption_volatility_vomma
    PRIVATE quant_finance
)

# Swaption volatility-curve vomma analytics
add_executable(swaption_volatility_curve_vomma
    examples/swaption_volatility_curve_vomma.cpp
)

target_link_libraries(swaption_volatility_curve_vomma
    PRIVATE quant_finance
)

add_executable(swaption_volatility_curve_ultima
    examples/swaption_volatility_curve_ultima.cpp
)
target_link_libraries(swaption_volatility_curve_ultima
    PRIVATE quant_finance
)

add_executable(swaption_volatility_curve_color
    examples/swaption_volatility_curve_color.cpp
)
target_link_libraries(swaption_volatility_curve_color
    PRIVATE quant_finance
)

add_executable(swaption_volatility_curve_speed
    examples/swaption_volatility_curve_speed.cpp
)
target_link_libraries(swaption_volatility_curve_speed
    PRIVATE quant_finance
)

add_executable(swaption_volatility_curve_jerk
    examples/swaption_volatility_curve_jerk.cpp
)
target_link_libraries(swaption_volatility_curve_jerk
    PRIVATE quant_finance
)

add_executable(swaption_volatility_curve_cross_vomma
    examples/swaption_volatility_curve_cross_vomma.cpp
)
target_link_libraries(swaption_volatility_curve_cross_vomma
    PRIVATE quant_finance
)

add_executable(swaption_volatility_curve_cross_ultima
    examples/swaption_volatility_curve_cross_ultima.cpp
)
target_link_libraries(swaption_volatility_curve_cross_ultima
    PRIVATE quant_finance
)

add_executable(swaption_volatility_curve_cross_ultima_convergence
    examples/swaption_volatility_curve_cross_ultima_convergence.cpp
)
target_link_libraries(swaption_volatility_curve_cross_ultima_convergence
    PRIVATE quant_finance
)

add_executable(swaption_volatility_curve_cross_ultima_benchmark
    examples/swaption_volatility_curve_cross_ultima_benchmark.cpp
)
target_link_libraries(swaption_volatility_curve_cross_ultima_benchmark
    PRIVATE quant_finance
)

add_executable(swaption_volatility_curve_cross_ultima_sparse_benchmark
    examples/swaption_volatility_curve_cross_ultima_sparse_benchmark.cpp
)
target_link_libraries(swaption_volatility_curve_cross_ultima_sparse_benchmark
    PRIVATE quant_finance
)

# Unit testing
include(CTest)

if(BUILD_TESTING)

    find_package(GTest REQUIRED)

    add_executable(quant_finance_tests
    tests/test_black_scholes.cpp
    tests/test_greeks.cpp
    tests/test_implied_volatility.cpp
    tests/test_binomial.cpp
    tests/test_monte_carlo.cpp
    tests/test_gbm.cpp
    tests/test_heston.cpp
    tests/test_heston_monte_carlo.cpp
    tests/test_heston_analytical.cpp
    tests/test_asian.cpp
    tests/test_barrier.cpp
    tests/test_finite_difference.cpp
    tests/test_volatility_surface.cpp
    tests/test_local_volatility.cpp
    tests/test_local_volatility_monte_carlo.cpp
    tests/test_sabr.cpp
    tests/test_vasicek.cpp
    tests/test_cir.cpp
    tests/test_interest_rate_calibration.cpp
    tests/test_interest_rate_derivative_calibration.cpp
    tests/test_interest_rate_derivative_risk.cpp
    tests/test_swaption_curve_risk.cpp
    tests/test_swaption_curve_duration.cpp
    tests/test_swaption_curve_convexity.cpp
    tests/test_swaption_curve_cross_gamma.cpp
    tests/test_swaption_curve_cross_vanna.cpp
    tests/test_swaption_volatility_vomma.cpp
    tests/test_swaption_volatility_curve_vomma.cpp
    tests/test_swaption_volatility_curve_ultima.cpp
    tests/test_swaption_volatility_curve_color.cpp
    tests/test_swaption_volatility_curve_speed.cpp
    tests/test_swaption_volatility_curve_jerk.cpp
    tests/test_swaption_volatility_curve_cross_vomma.cpp
    tests/test_swaption_volatility_curve_cross_ultima.cpp
    tests/test_bond_analytics.cpp
    tests/test_bond_risk.cpp
    tests/test_interest_rate_derivatives.cpp
    tests/test_bond_portfolio.cpp
    tests/test_bond_options.cpp
    tests/test_coupon_bond_options.cpp
    )

    target_link_libraries(quant_finance_tests
        PRIVATE
        quant_finance
        GTest::gtest_main
    )

    include(GoogleTest)

    gtest_discover_tests(quant_finance_tests)

endif()
# European zero-coupon bond option pricing
add_executable(bond_options
    examples/bond_options.cpp
)

target_link_libraries(bond_options
    PRIVATE quant_finance
)


# European coupon-bond option pricing
add_executable(coupon_bond_options
    examples/coupon_bond_options.cpp
)

target_link_libraries(coupon_bond_options
    PRIVATE quant_finance
)
