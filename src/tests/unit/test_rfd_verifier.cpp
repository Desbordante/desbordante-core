#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "core/algorithms/algo_factory.h"
#include "core/algorithms/rfd/distance_metric.h"
#include "core/algorithms/rfd/rfd.h"
#include "core/algorithms/rfd/rfd_verifier/rfd_verifier.h"
#include "core/config/exceptions.h"
#include "core/config/names.h"
#include "tests/common/all_csv_configs.h"

namespace tests {
namespace {

using algos::rfd::RFD;
using algos::rfd::RFDVerifier;
using RowPair = RFDVerifier::RowPair;
namespace names = config::names;

RFD MakeRfd(std::vector<std::size_t> lhs_indices, std::size_t rhs_index) {
    RFD rfd = {};
    rfd.lhs_indices = std::move(lhs_indices);
    rfd.rhs_index = rhs_index;
    return rfd;
}

algos::StdParamsMap MakeParams(CSVConfig const& csv_config, RFD rfd, double min_confidence = 1.0) {
    algos::StdParamsMap params = {
            {names::kCsvConfig, csv_config},
            {names::kRfd, std::move(rfd)},
            {names::kMinimumConfidence, min_confidence},
    };
    return params;
}

std::unique_ptr<RFDVerifier> CreateVerifier(algos::StdParamsMap const& params) {
    return algos::CreateAndLoadAlgorithm<RFDVerifier>(params);
}

}  // namespace

TEST(RFDVerifier, CalculatesStatisticsAndViolations) {
    auto verifier = CreateVerifier(MakeParams(kRfdVerifierBasic, MakeRfd({0}, 1), 0.5));

    verifier->Execute();

    EXPECT_FALSE(verifier->Holds());
    EXPECT_DOUBLE_EQ(verifier->GetSupport(), 0.5);
    EXPECT_DOUBLE_EQ(verifier->GetConfidence(), 1.0 / 3.0);
    EXPECT_EQ(verifier->GetViolations(), (std::vector<RowPair>{{0, 2}, {1, 2}}));
}

TEST(RFDVerifier, HoldsWhenConfidenceEqualsMinimumConfidence) {
    auto verifier = CreateVerifier(MakeParams(kRfdVerifierBasic, MakeRfd({0}, 1), 1.0 / 3.0));

    verifier->Execute();

    EXPECT_TRUE(verifier->Holds());
    EXPECT_DOUBLE_EQ(verifier->GetConfidence(), 1.0 / 3.0);
}

TEST(RFDVerifier, CalculatesZeroConfidence) {
    auto verifier = CreateVerifier(MakeParams(kRfdVerifierZeroConfidence, MakeRfd({0}, 1), 0.0));

    verifier->Execute();

    EXPECT_TRUE(verifier->Holds());
    EXPECT_DOUBLE_EQ(verifier->GetSupport(), 1.0 / 6.0);
    EXPECT_DOUBLE_EQ(verifier->GetConfidence(), 0.0);
    EXPECT_EQ(verifier->GetViolations(), (std::vector<RowPair>{{0, 1}}));
}

TEST(RFDVerifier, ReturnsZeroStatisticsWhenNoPairMatchesLhs) {
    auto verifier = CreateVerifier(MakeParams(kRfdTwoRows, MakeRfd({0}, 1), 0.1));

    verifier->Execute();

    EXPECT_FALSE(verifier->Holds());
    EXPECT_DOUBLE_EQ(verifier->GetSupport(), 0.0);
    EXPECT_DOUBLE_EQ(verifier->GetConfidence(), 0.0);
    EXPECT_TRUE(verifier->GetViolations().empty());
}

TEST(RFDVerifier, ChecksAllAttributesInCompositeLhs) {
    auto verifier = CreateVerifier(MakeParams(kRfdDuplicates, MakeRfd({0, 2}, 1), 0.6));

    verifier->Execute();

    EXPECT_FALSE(verifier->Holds());
    EXPECT_DOUBLE_EQ(verifier->GetSupport(), 17.0 / 105.0);
    EXPECT_DOUBLE_EQ(verifier->GetConfidence(), 10.0 / 17.0);
    EXPECT_EQ(
            verifier->GetViolations(),
            (std::vector<RowPair>{{0, 13}, {1, 13}, {2, 13}, {3, 13}, {4, 14}, {5, 14}, {6, 14}}));
}

TEST(RFDVerifier, NullAndEmptyValuesNeverMatch) {
    auto verifier = CreateVerifier(MakeParams(kRfdMixedNulls, MakeRfd({1}, 0), 0.0));

    verifier->Execute();

    EXPECT_TRUE(verifier->Holds());
    EXPECT_DOUBLE_EQ(verifier->GetSupport(), 1.0 / 6.0);
    EXPECT_DOUBLE_EQ(verifier->GetConfidence(), 0.0);
    EXPECT_EQ(verifier->GetViolations(), (std::vector<RowPair>{{2, 3}}));
}

TEST(RFDVerifier, AppliesCustomMetricsAndPerColumnSimilarityThresholds) {
    algos::StdParamsMap params = MakeParams(kRfdTwoRows, MakeRfd({0}, 1), 0.0);
    params[names::kCustomMetrics] = config::CustomMetricsOptionType{
            algos::rfd::AbsoluteDifferenceMetric(), algos::rfd::AbsoluteDifferenceMetric()};
    params[names::kRfdMinSimilarity] = std::vector<double>{0.5, 0.500001};
    auto verifier = CreateVerifier(params);

    verifier->Execute();

    EXPECT_TRUE(verifier->Holds());
    EXPECT_DOUBLE_EQ(verifier->GetSupport(), 1.0);
    EXPECT_DOUBLE_EQ(verifier->GetConfidence(), 0.0);
    EXPECT_EQ(verifier->GetViolations(), (std::vector<RowPair>{{0, 1}}));
}

TEST(RFDVerifier, ExpandsSingleSimilarityThresholdForAllColumns) {
    algos::StdParamsMap params = MakeParams(kRfdTwoRows, MakeRfd({0}, 1));
    params[names::kCustomMetrics] = config::CustomMetricsOptionType{
            algos::rfd::AbsoluteDifferenceMetric(), algos::rfd::AbsoluteDifferenceMetric()};
    params[names::kRfdMinSimilarity] = std::vector<double>{0.5};
    auto verifier = CreateVerifier(params);

    verifier->Execute();

    EXPECT_TRUE(verifier->Holds());
    EXPECT_DOUBLE_EQ(verifier->GetSupport(), 1.0);
    EXPECT_DOUBLE_EQ(verifier->GetConfidence(), 1.0);
    EXPECT_TRUE(verifier->GetViolations().empty());
}

TEST(RFDVerifier, ReplacesNullMetricsWithEqualityMetric) {
    algos::StdParamsMap params = MakeParams(kRfdVerifierBasic, MakeRfd({0}, 1), 0.5);
    params[names::kCustomMetrics] = config::CustomMetricsOptionType(2, nullptr);
    auto verifier = CreateVerifier(params);

    verifier->Execute();

    EXPECT_DOUBLE_EQ(verifier->GetSupport(), 0.5);
    EXPECT_DOUBLE_EQ(verifier->GetConfidence(), 1.0 / 3.0);
    EXPECT_EQ(verifier->GetViolations(), (std::vector<RowPair>{{0, 2}, {1, 2}}));
}

TEST(RFDVerifier, SupportsRepeatedExecutionWithDifferentRfds) {
    auto verifier = CreateVerifier(MakeParams(kRfdVerifierBasic, MakeRfd({0}, 1), 0.5));

    verifier->Execute();
    ASSERT_EQ(verifier->GetViolations().size(), 2);

    algos::ConfigureFromMap(*verifier, MakeParams(kRfdVerifierBasic, MakeRfd({1}, 0)));
    verifier->Execute();

    EXPECT_TRUE(verifier->Holds());
    EXPECT_DOUBLE_EQ(verifier->GetSupport(), 1.0 / 6.0);
    EXPECT_DOUBLE_EQ(verifier->GetConfidence(), 1.0);
    EXPECT_TRUE(verifier->GetViolations().empty());

    algos::ConfigureFromMap(*verifier, MakeParams(kRfdVerifierBasic, MakeRfd({0}, 1), 0.5));
    verifier->Execute();

    EXPECT_FALSE(verifier->Holds());
    EXPECT_EQ(verifier->GetViolations(), (std::vector<RowPair>{{0, 2}, {1, 2}}));
}

TEST(RFDVerifier, SupportsThirtyTwoColumnTable) {
    auto verifier = CreateVerifier(MakeParams(kRfd32Attrs, MakeRfd({31}, 0), 0.0));

    EXPECT_NO_THROW(verifier->Execute());
    EXPECT_DOUBLE_EQ(verifier->GetSupport(), 0.0);
    EXPECT_DOUBLE_EQ(verifier->GetConfidence(), 0.0);
}

TEST(RFDVerifier, RejectsTableWithFewerThanTwoRows) {
    EXPECT_THROW(CreateVerifier(MakeParams(kRfdSingleRow, MakeRfd({0}, 1))),
                 config::ConfigurationError);
}

TEST(RFDVerifier, RejectsTableWithFewerThanTwoColumns) {
    EXPECT_THROW(CreateVerifier(MakeParams(kTestSingleColumn, MakeRfd({0}, 1))),
                 config::ConfigurationError);
}

TEST(RFDVerifier, RejectsMissingRfd) {
    algos::StdParamsMap const params = {
            {names::kCsvConfig, kRfdVerifierBasic},
    };

    EXPECT_THROW(CreateVerifier(params), config::ConfigurationError);
}

class RFDVerifierInvalidRfdTest : public ::testing::TestWithParam<RFD> {};

TEST_P(RFDVerifierInvalidRfdTest, RejectsInvalidRfd) {
    EXPECT_THROW(CreateVerifier(MakeParams(kRfdVerifierBasic, GetParam())),
                 config::ConfigurationError);
}

INSTANTIATE_TEST_SUITE_P(InvalidRfds, RFDVerifierInvalidRfdTest,
                         ::testing::Values(MakeRfd({}, 1), MakeRfd({2}, 1), MakeRfd({0}, 2),
                                           MakeRfd({0}, 0), MakeRfd({0, 0}, 1)));

class RFDVerifierInvalidMinSimilarityTest : public ::testing::TestWithParam<std::vector<double>> {};

TEST_P(RFDVerifierInvalidMinSimilarityTest, RejectsInvalidSimilarityThresholds) {
    algos::StdParamsMap params = MakeParams(kRfdVerifierBasic, MakeRfd({0}, 1));
    params[names::kRfdMinSimilarity] = GetParam();

    EXPECT_THROW(CreateVerifier(params), config::ConfigurationError);
}

INSTANTIATE_TEST_SUITE_P(
        InvalidSimilarityThresholds, RFDVerifierInvalidMinSimilarityTest,
        ::testing::Values(std::vector<double>{}, std::vector<double>{1.0, 1.0, 1.0},
                          std::vector<double>{-0.001, 1.0}, std::vector<double>{1.001, 1.0},
                          std::vector<double>{std::numeric_limits<double>::quiet_NaN(), 1.0}));

class RFDVerifierInvalidMinConfidenceTest : public ::testing::TestWithParam<double> {};

TEST_P(RFDVerifierInvalidMinConfidenceTest, RejectsInvalidConfidenceThreshold) {
    EXPECT_THROW(CreateVerifier(MakeParams(kRfdVerifierBasic, MakeRfd({0}, 1), GetParam())),
                 config::ConfigurationError);
}

INSTANTIATE_TEST_SUITE_P(InvalidConfidenceThresholds, RFDVerifierInvalidMinConfidenceTest,
                         ::testing::Values(-0.001, 1.001,
                                           std::numeric_limits<double>::quiet_NaN()));

TEST(RFDVerifier, RejectsMetricCountDifferentFromColumnCount) {
    algos::StdParamsMap params = MakeParams(kRfdVerifierBasic, MakeRfd({0}, 1));
    params[names::kCustomMetrics] = config::CustomMetricsOptionType{algos::rfd::EqualityMetric()};

    EXPECT_THROW(CreateVerifier(params), config::ConfigurationError);
}

TEST(RFDVerifier, RejectsMetricIncompatibleWithColumnType) {
    algos::StdParamsMap params = MakeParams(kRfdVerifierBasic, MakeRfd({0}, 1));
    params[names::kCustomMetrics] = config::CustomMetricsOptionType{
            algos::rfd::AbsoluteDifferenceMetric(), algos::rfd::EqualityMetric()};
    auto verifier = CreateVerifier(params);

    EXPECT_THROW(verifier->Execute(), std::domain_error);
}

}  // namespace tests
