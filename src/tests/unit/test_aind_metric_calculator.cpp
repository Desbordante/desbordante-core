#include <gtest/gtest.h>

#include "core/algorithms/ind/aind_metric/aind_metric_calculator.h"

namespace tests {

using algos::AINDMeasure;
using algos::aind_metric_calculator::AINDMetricCalculator;

TEST(AINDMetricCalculatorTest, CalculatesG3) {
    EXPECT_DOUBLE_EQ(AINDMetricCalculator::CalculateG3(3, 8), 5.0 / 8.0);
    EXPECT_DOUBLE_EQ(AINDMetricCalculator::CalculateG3(0, 8), 1.0);
    EXPECT_DOUBLE_EQ(AINDMetricCalculator::CalculateG3(8, 8), 0.0);
}

TEST(AINDMetricCalculatorTest, CalculatesG3Prime) {
    EXPECT_DOUBLE_EQ(AINDMetricCalculator::CalculateG3Prime(2, 6), 2.0 / 6.0);
    EXPECT_DOUBLE_EQ(AINDMetricCalculator::CalculateG3Prime(0, 6), 0.0);
    EXPECT_DOUBLE_EQ(AINDMetricCalculator::CalculateG3Prime(6, 6), 1.0);
}

TEST(AINDMetricCalculatorTest, CalculatesG3Error) {
    EXPECT_DOUBLE_EQ(AINDMetricCalculator::CalculateError(AINDMeasure::kG3, 3, 8), 3.0 / 8.0);
}

TEST(AINDMetricCalculatorTest, CalculatesG3PrimeError) {
    EXPECT_DOUBLE_EQ(AINDMetricCalculator::CalculateError(AINDMeasure::kG3Prime, 2, 6), 2.0 / 6.0);
}

TEST(AINDMetricCalculatorTest, CalculatesG3ErrorUsingRowCounts) {
    EXPECT_DOUBLE_EQ(AINDMetricCalculator::CalculateError(AINDMeasure::kG3,
                                                          3,  // violating rows
                                                          8,  // LHS rows
                                                          2,  // violating clusters
                                                          6   // unique LHS values
                                                          ),
                     3.0 / 8.0);
}

TEST(AINDMetricCalculatorTest, CalculatesG3PrimeErrorUsingClusterCounts) {
    EXPECT_DOUBLE_EQ(AINDMetricCalculator::CalculateError(AINDMeasure::kG3Prime,
                                                          3,  // violating rows
                                                          8,  // LHS rows
                                                          2,  // violating clusters
                                                          6   // unique LHS values
                                                          ),
                     2.0 / 6.0);
}

TEST(AINDMetricCalculatorTest, HandlesZeroDenominator) {
    EXPECT_DOUBLE_EQ(AINDMetricCalculator::CalculateG3(0, 0), 1.0);
    EXPECT_DOUBLE_EQ(AINDMetricCalculator::CalculateG3Prime(0, 0), 0.0);

    EXPECT_DOUBLE_EQ(AINDMetricCalculator::CalculateError(AINDMeasure::kG3, 0, 0), 0.0);
    EXPECT_DOUBLE_EQ(AINDMetricCalculator::CalculateError(AINDMeasure::kG3Prime, 0, 0), 0.0);
}

TEST(AINDMetricCalculatorTest, HandlesZeroDenominatorInExtendedOverload) {
    EXPECT_DOUBLE_EQ(AINDMetricCalculator::CalculateError(AINDMeasure::kG3, 0, 0, 0, 0), 0.0);
    EXPECT_DOUBLE_EQ(AINDMetricCalculator::CalculateError(AINDMeasure::kG3Prime, 0, 0, 0, 0), 0.0);
}

}  // namespace tests
