#include "quant/interest_rate_derivatives.hpp"

#include <gtest/gtest.h>
#include <cmath>

namespace quant {
namespace {

TEST(InterestRateDerivatives, VasicekCapletIsDeterministicAtZeroVolatility)
{
    VasicekParameters p{0.6, 0.05, 0.0};

    const auto result = vasicek_caplet_price_mc(
        0.04, 1.0, 1.25, 0.04, 1000000.0,
        1000, 100, p);

    EXPECT_TRUE(std::isfinite(result.price));
    EXPECT_GE(result.price, 0.0);
    EXPECT_DOUBLE_EQ(result.standard_error, 0.0);
}

TEST(InterestRateDerivatives, VasicekFloorletIsDeterministicAtZeroVolatility)
{
    VasicekParameters p{0.6, 0.05, 0.0};

    const auto result = vasicek_floorlet_price_mc(
        0.04, 1.0, 1.25, 0.04, 1000000.0,
        1000, 100, p);

    EXPECT_TRUE(std::isfinite(result.price));
    EXPECT_GE(result.price, 0.0);
    EXPECT_DOUBLE_EQ(result.standard_error, 0.0);
}

TEST(InterestRateDerivatives, CIRCapletIsDeterministicAtZeroVolatility)
{
    CIRParameters p{0.7, 0.05, 0.0};

    const auto result = cir_caplet_price_mc(
        0.04, 1.0, 1.25, 0.04, 1000000.0,
        1000, 100, p);

    EXPECT_TRUE(std::isfinite(result.price));
    EXPECT_GE(result.price, 0.0);
    EXPECT_DOUBLE_EQ(result.standard_error, 0.0);
}

TEST(InterestRateDerivatives, CIRFloorletIsDeterministicAtZeroVolatility)
{
    CIRParameters p{0.7, 0.05, 0.0};

    const auto result = cir_floorlet_price_mc(
        0.04, 1.0, 1.25, 0.04, 1000000.0,
        1000, 100, p);

    EXPECT_TRUE(std::isfinite(result.price));
    EXPECT_GE(result.price, 0.0);
    EXPECT_DOUBLE_EQ(result.standard_error, 0.0);
}

TEST(InterestRateDerivatives, VasicekResultsAreReproducible)
{
    VasicekParameters p{0.6, 0.05, 0.015};

    const auto first = vasicek_caplet_price_mc(
        0.04, 1.0, 1.25, 0.04, 1000000.0,
        100, 1000, p, 123);

    const auto second = vasicek_caplet_price_mc(
        0.04, 1.0, 1.25, 0.04, 1000000.0,
        100, 1000, p, 123);

    EXPECT_DOUBLE_EQ(first.price, second.price);
    EXPECT_DOUBLE_EQ(first.standard_error, second.standard_error);
}

TEST(InterestRateDerivatives, CIRResultsAreReproducible)
{
    CIRParameters p{0.7, 0.05, 0.08};

    const auto first = cir_floorlet_price_mc(
        0.04, 1.0, 1.25, 0.04, 1000000.0,
        100, 1000, p, 123);

    const auto second = cir_floorlet_price_mc(
        0.04, 1.0, 1.25, 0.04, 1000000.0,
        100, 1000, p, 123);

    EXPECT_DOUBLE_EQ(first.price, second.price);
    EXPECT_DOUBLE_EQ(first.standard_error, second.standard_error);
}

TEST(InterestRateDerivatives, ConfidenceIntervalContainsPrice)
{
    VasicekParameters p{0.6, 0.05, 0.015};

    const auto result = vasicek_caplet_price_mc(
        0.04, 1.0, 1.25, 0.04, 1000000.0,
        100, 2000, p);

    EXPECT_LE(result.confidence_interval_lower, result.price);
    EXPECT_GE(result.confidence_interval_upper, result.price);
    EXPECT_EQ(result.simulations, 2000);
}

TEST(InterestRateDerivatives, RejectsInvalidResetAndPaymentDates)
{
    VasicekParameters p{0.6, 0.05, 0.015};

    EXPECT_THROW(
        vasicek_caplet_price_mc(
            0.04, 0.0, 1.25, 0.04, 1000.0, 100, 100, p),
        std::invalid_argument);

    EXPECT_THROW(
        vasicek_floorlet_price_mc(
            0.04, 1.0, 1.0, 0.04, 1000.0, 100, 100, p),
        std::invalid_argument);
}

TEST(InterestRateDerivatives, RejectsInvalidSimulationSettings)
{
    VasicekParameters p{0.6, 0.05, 0.015};

    EXPECT_THROW(
        vasicek_caplet_price_mc(
            0.04, 1.0, 1.25, 0.04, 1000.0, 0, 100, p),
        std::invalid_argument);

    EXPECT_THROW(
        vasicek_floorlet_price_mc(
            0.04, 1.0, 1.25, 0.04, 1000.0, 100, 1, p),
        std::invalid_argument);
}

TEST(InterestRateDerivatives, RejectsNegativeInitialCIRRate)
{
    CIRParameters p{0.7, 0.05, 0.08};

    EXPECT_THROW(
        cir_caplet_price_mc(
            -0.01, 1.0, 1.25, 0.04, 1000.0,
            100, 100, p),
        std::invalid_argument);
}

TEST(InterestRateDerivatives, VasicekAcceptsNegativeInitialRate)
{
    VasicekParameters p{0.6, 0.02, 0.01};

    const auto result = vasicek_caplet_price_mc(
        -0.01, 1.0, 1.25, 0.02, 1000000.0,
        100, 1000, p);

    EXPECT_TRUE(std::isfinite(result.price));
    EXPECT_GE(result.price, 0.0);
}

TEST(Swaptions, VasicekPayerIsDeterministicAtZeroVolatility)
{
    VasicekParameters p{0.6, 0.05, 0.0};
    const std::vector<double> dates{2.0, 3.0, 4.0, 5.0};

    const auto result = vasicek_payer_swaption_price_mc(
        0.04, 1.0, dates, 0.04, 1000000.0,
        100, 100, p);

    EXPECT_TRUE(std::isfinite(result.price));
    EXPECT_GE(result.price, 0.0);
    EXPECT_DOUBLE_EQ(result.standard_error, 0.0);
}

TEST(Swaptions, VasicekReceiverIsDeterministicAtZeroVolatility)
{
    VasicekParameters p{0.6, 0.05, 0.0};
    const std::vector<double> dates{2.0, 3.0, 4.0, 5.0};

    const auto result = vasicek_receiver_swaption_price_mc(
        0.04, 1.0, dates, 0.04, 1000000.0,
        100, 100, p);

    EXPECT_TRUE(std::isfinite(result.price));
    EXPECT_GE(result.price, 0.0);
    EXPECT_DOUBLE_EQ(result.standard_error, 0.0);
}

TEST(Swaptions, CIRPayerIsDeterministicAtZeroVolatility)
{
    CIRParameters p{0.7, 0.05, 0.0};
    const std::vector<double> dates{2.0, 3.0, 4.0, 5.0};

    const auto result = cir_payer_swaption_price_mc(
        0.04, 1.0, dates, 0.04, 1000000.0,
        100, 100, p);

    EXPECT_TRUE(std::isfinite(result.price));
    EXPECT_GE(result.price, 0.0);
    EXPECT_DOUBLE_EQ(result.standard_error, 0.0);
}

TEST(Swaptions, CIRReceiverIsDeterministicAtZeroVolatility)
{
    CIRParameters p{0.7, 0.05, 0.0};
    const std::vector<double> dates{2.0, 3.0, 4.0, 5.0};

    const auto result = cir_receiver_swaption_price_mc(
        0.04, 1.0, dates, 0.04, 1000000.0,
        100, 100, p);

    EXPECT_TRUE(std::isfinite(result.price));
    EXPECT_GE(result.price, 0.0);
    EXPECT_DOUBLE_EQ(result.standard_error, 0.0);
}

TEST(Swaptions, VasicekResultsAreReproducible)
{
    VasicekParameters p{0.6, 0.05, 0.015};
    const std::vector<double> dates{2.0, 3.0, 4.0, 5.0};

    const auto first = vasicek_payer_swaption_price_mc(
        0.04, 1.0, dates, 0.04, 1000000.0,
        100, 1000, p, 123);

    const auto second = vasicek_payer_swaption_price_mc(
        0.04, 1.0, dates, 0.04, 1000000.0,
        100, 1000, p, 123);

    EXPECT_DOUBLE_EQ(first.price, second.price);
    EXPECT_DOUBLE_EQ(first.standard_error, second.standard_error);
}

TEST(Swaptions, CIRResultsAreReproducible)
{
    CIRParameters p{0.7, 0.05, 0.08};
    const std::vector<double> dates{2.0, 3.0, 4.0, 5.0};

    const auto first = cir_receiver_swaption_price_mc(
        0.04, 1.0, dates, 0.04, 1000000.0,
        100, 1000, p, 123);

    const auto second = cir_receiver_swaption_price_mc(
        0.04, 1.0, dates, 0.04, 1000000.0,
        100, 1000, p, 123);

    EXPECT_DOUBLE_EQ(first.price, second.price);
    EXPECT_DOUBLE_EQ(first.standard_error, second.standard_error);
}

TEST(Swaptions, PricesAreNonnegativeAndConfidenceIntervalsValid)
{
    VasicekParameters p{0.6, 0.05, 0.015};
    const std::vector<double> dates{2.0, 3.0, 4.0, 5.0};

    const auto payer = vasicek_payer_swaption_price_mc(
        0.04, 1.0, dates, 0.04, 1000000.0,
        100, 2000, p);

    const auto receiver = vasicek_receiver_swaption_price_mc(
        0.04, 1.0, dates, 0.04, 1000000.0,
        100, 2000, p);

    EXPECT_GE(payer.price, 0.0);
    EXPECT_GE(receiver.price, 0.0);

    EXPECT_LE(payer.confidence_interval_lower, payer.price);
    EXPECT_GE(payer.confidence_interval_upper, payer.price);

    EXPECT_LE(receiver.confidence_interval_lower, receiver.price);
    EXPECT_GE(receiver.confidence_interval_upper, receiver.price);

    EXPECT_EQ(payer.simulations, 2000);
    EXPECT_EQ(receiver.simulations, 2000);
}

TEST(Swaptions, RejectsInvalidPaymentSchedules)
{
    VasicekParameters p{0.6, 0.05, 0.015};

    EXPECT_THROW(
        vasicek_payer_swaption_price_mc(
            0.04, 1.0, {}, 0.04, 1000.0, 100, 100, p),
        std::invalid_argument);

    EXPECT_THROW(
        vasicek_payer_swaption_price_mc(
            0.04, 1.0, {2.0, 2.0, 3.0},
            0.04, 1000.0, 100, 100, p),
        std::invalid_argument);

    EXPECT_THROW(
        vasicek_receiver_swaption_price_mc(
            0.04, 1.0, {0.5, 2.0},
            0.04, 1000.0, 100, 100, p),
        std::invalid_argument);
}

TEST(Swaptions, RejectsInvalidSimulationSettings)
{
    VasicekParameters p{0.6, 0.05, 0.015};
    const std::vector<double> dates{2.0, 3.0, 4.0};

    EXPECT_THROW(
        vasicek_payer_swaption_price_mc(
            0.04, 1.0, dates, 0.04, 1000.0,
            0, 100, p),
        std::invalid_argument);

    EXPECT_THROW(
        vasicek_receiver_swaption_price_mc(
            0.04, 1.0, dates, 0.04, 1000.0,
            100, 1, p),
        std::invalid_argument);
}

TEST(Swaptions, RejectsNegativeInitialCIRRate)
{
    CIRParameters p{0.7, 0.05, 0.08};
    const std::vector<double> dates{2.0, 3.0, 4.0};

    EXPECT_THROW(
        cir_payer_swaption_price_mc(
            -0.01, 1.0, dates, 0.04, 1000.0,
            100, 100, p),
        std::invalid_argument);
}


TEST(BermudanSwaptions, VasicekPayerAndReceiverPricing)
{
    VasicekParameters p{0.6, 0.05, 0.015};
    const std::vector<double> exercise{0.5, 1.0};
    const std::vector<double> payments{2.0, 3.0, 4.0, 5.0};

    const auto payer = vasicek_bermudan_payer_swaption_price_mc(
        0.04, exercise, payments, 0.04, 1000000.0,
        100, 3000, p, 42);

    const auto receiver = vasicek_bermudan_receiver_swaption_price_mc(
        0.04, exercise, payments, 0.04, 1000000.0,
        100, 3000, p, 42);

    EXPECT_GE(payer.price, 0.0);
    EXPECT_GE(receiver.price, 0.0);

    EXPECT_TRUE(std::isfinite(payer.price));
    EXPECT_TRUE(std::isfinite(receiver.price));

    EXPECT_LE(payer.confidence_interval_lower, payer.price);
    EXPECT_GE(payer.confidence_interval_upper, payer.price);

    EXPECT_LE(receiver.confidence_interval_lower, receiver.price);
    EXPECT_GE(receiver.confidence_interval_upper, receiver.price);

    EXPECT_EQ(payer.simulations, 3000);
    EXPECT_EQ(receiver.simulations, 3000);
}

TEST(BermudanSwaptions, CIRPayerAndReceiverPricing)
{
    CIRParameters p{0.7, 0.05, 0.08};
    const std::vector<double> exercise{0.5, 1.0};
    const std::vector<double> payments{2.0, 3.0, 4.0, 5.0};

    const auto payer = cir_bermudan_payer_swaption_price_mc(
        0.04, exercise, payments, 0.04, 1000000.0,
        100, 3000, p, 42);

    const auto receiver = cir_bermudan_receiver_swaption_price_mc(
        0.04, exercise, payments, 0.04, 1000000.0,
        100, 3000, p, 42);

    EXPECT_GE(payer.price, 0.0);
    EXPECT_GE(receiver.price, 0.0);

    EXPECT_TRUE(std::isfinite(payer.price));
    EXPECT_TRUE(std::isfinite(receiver.price));

    EXPECT_LE(payer.confidence_interval_lower, payer.price);
    EXPECT_GE(payer.confidence_interval_upper, payer.price);

    EXPECT_LE(receiver.confidence_interval_lower, receiver.price);
    EXPECT_GE(receiver.confidence_interval_upper, receiver.price);

    EXPECT_EQ(payer.simulations, 3000);
    EXPECT_EQ(receiver.simulations, 3000);
}

TEST(BermudanSwaptions, VasicekPricingIsReproducible)
{
    VasicekParameters p{0.6, 0.05, 0.015};
    const std::vector<double> exercise{0.5, 1.0};
    const std::vector<double> payments{2.0, 3.0, 4.0, 5.0};

    const auto first = vasicek_bermudan_payer_swaption_price_mc(
        0.04, exercise, payments, 0.04, 1000000.0,
        100, 1000, p, 123);

    const auto second = vasicek_bermudan_payer_swaption_price_mc(
        0.04, exercise, payments, 0.04, 1000000.0,
        100, 1000, p, 123);

    EXPECT_DOUBLE_EQ(first.price, second.price);
    EXPECT_DOUBLE_EQ(first.standard_error, second.standard_error);
}

TEST(BermudanSwaptions, RejectsInvalidSchedules)
{
    VasicekParameters p{0.6, 0.05, 0.015};

    EXPECT_THROW(
        vasicek_bermudan_payer_swaption_price_mc(
            0.04, {0.5, 1.0}, {1.0, 2.0},
            0.04, 1000.0, 100, 100, p),
        std::invalid_argument);

    EXPECT_THROW(
        vasicek_bermudan_receiver_swaption_price_mc(
            0.04, {1.0, 0.5}, {2.0, 3.0},
            0.04, 1000.0, 100, 100, p),
        std::invalid_argument);
}


} // namespace
} // namespace quant
