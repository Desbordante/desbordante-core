#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

#include <gtest/gtest.h>

#include "core/algorithms/algo_factory.h"
#include "core/algorithms/pattern_fd/model/pattern.h"
#include "core/algorithms/pattern_fd/model/pattern_fd.h"
#include "core/algorithms/pattern_fd/verifier/highlight.h"
#include "core/algorithms/pattern_fd/verifier/pattern_fd_verifier.h"
#include "core/config/exceptions.h"
#include "core/config/names_and_descriptions.h"
#include "tests/common/all_csv_configs.h"

namespace tests {
namespace {

using algos::pattern_fd::Highlight;
using algos::pattern_fd::Pattern;
using algos::pattern_fd::PatternFD;
using algos::pattern_fd::PatternFDVerifier;
using algos::pattern_fd::TableauRow;
using config::names::kCheckCaptureAmbiguity, config::names::kCsvConfig,
        config::names::kMaxRhsDeviation, config::names::kMinPatternFDCoverage,
        config::names::kMinPatternInclusion, config::names::kPatternFDRule;
using Cluster = Highlight::Cluster;

constexpr config::IndexType kCity = 2;
constexpr config::IndexType kZip = 3;
constexpr config::IndexType kLicenseNumber = 4;
Pattern const kWildcard = Pattern::Wildcard();
Pattern const kGermantown("<GERMANTOWN>");
Pattern const kGaithersburg("<GAITHERSBURG>");
Pattern const kAbsentCity("<ABSENT>");

class PatternFDVerifierTest : public ::testing::Test {
protected:
    PatternFDVerifier verifier_;

    void SetUp() override {
        algos::LoadAlgorithmData(verifier_, {{kCsvConfig, kLicenses}});
    }

    void Verify(PatternFD const& rule, algos::StdParamsMap options = {}) {
        options.emplace(kPatternFDRule, rule);
        algos::ConfigureFromMap(verifier_, options);
        verifier_.Execute();
    }
};

void ExpectHighlight(Highlight const& actual, size_t row, Cluster const& cluster,
                     Cluster const& unmatched, std::vector<Cluster> const& groups) {
    EXPECT_EQ(actual.GetTableauRow(), row);
    EXPECT_EQ(actual.GetCluster(), cluster);
    EXPECT_EQ(actual.GetUnmatchedRows(), unmatched);
    EXPECT_TRUE(std::ranges::is_permutation(actual.GetViolatingGroups(), groups))
            << "Expected " << testing::PrintToString(groups) << ", got "
            << testing::PrintToString(actual.GetViolatingGroups());
}

TEST_F(PatternFDVerifierTest, GroupsByCapturesThatAreUniqueOnTheData) {
    Pattern const prefix(R"(\LU*<\LU{6}>\LU*\D{3})");
    ASSERT_TRUE(prefix.IsAmbiguous());
    PatternFD const rule{
            {kLicenseNumber, kZip}, {kCity}, {{{prefix, Pattern(R"(<208>\D{2})")}, {kWildcard}}}};
    Verify(rule, {{kCheckCaptureAmbiguity, true}});

    EXPECT_FALSE(verifier_.Holds());
    EXPECT_EQ(verifier_.GetLhsCoverage(), 9);
    EXPECT_DOUBLE_EQ(verifier_.GetMaxRhsDeviation(), 1.0 / 9);
    auto const& highlights = verifier_.GetHighlights();
    ASSERT_EQ(highlights.size(), 1);
    ExpectHighlight(highlights[0], 0, {0, 1, 3, 4, 9, 11}, {}, {{0}});
}

TEST_F(PatternFDVerifierTest, CountsOverlappingRowsOnceAndReportsEachViolation) {
    PatternFD const rule{{kCity},
                         {kZip, kLicenseNumber},
                         {{{kGermantown}, {Pattern(R"(208<\D{2}>)"), Pattern(R"(<CBWLCC>\D{3})")}},
                          {{kGermantown}, {Pattern(R"(<208>\D{2})"), Pattern(R"(<\LU+>\D{3})")}}}};
    Verify(rule, {{kMaxRhsDeviation, 0.8}});

    EXPECT_TRUE(verifier_.Holds());
    EXPECT_EQ(verifier_.GetLhsCoverage(), 5);
    EXPECT_EQ(verifier_.GetMinPatternInclusion(), 5);
    EXPECT_DOUBLE_EQ(verifier_.GetMaxRhsDeviation(), 0.8);
    auto const& highlights = verifier_.GetHighlights();
    ASSERT_EQ(highlights.size(), 2);
    Cluster const rows{2, 5, 7, 8, 10};
    ExpectHighlight(highlights[0], 0, rows, {2, 5}, {{7}, {8}, {10}});
    ExpectHighlight(highlights[1], 1, rows, {2}, {{5}});
}

TEST_F(PatternFDVerifierTest, AppliesInclusiveThresholdsIndependently) {
    PatternFD rule{{kCity},
                   {kLicenseNumber},
                   {{{kGaithersburg}, {Pattern(R"(<BBWLHR>\D{3})")}},
                    {{kGermantown}, {Pattern(R"(<CBWLCC>\D{3})")}}}};
    auto holds = [&](unsigned coverage, unsigned inclusion, double deviation) {
        Verify(rule, {{kMinPatternFDCoverage, coverage},
                      {kMinPatternInclusion, inclusion},
                      {kMaxRhsDeviation, deviation}});
        return verifier_.Holds();
    };
    EXPECT_TRUE(holds(10, 5, 0.4));
    EXPECT_FALSE(holds(11, 5, 0.4));
    EXPECT_FALSE(holds(10, 6, 0.4));
    EXPECT_FALSE(holds(10, 5, 0.2));

    rule.tableau.push_back({{kAbsentCity}, {kWildcard}});
    EXPECT_FALSE(holds(10, 1, 0.4));
    EXPECT_EQ(verifier_.GetLhsCoverage(), 10);
    EXPECT_EQ(verifier_.GetMinPatternInclusion(), 0);
    EXPECT_DOUBLE_EQ(verifier_.GetMaxRhsDeviation(), 0.4);
}

TEST_F(PatternFDVerifierTest, ReplacesResultsWhenTheRuleChanges) {
    Verify({{}, {kCity}, {{{}, {kWildcard}}, {{}, {kAbsentCity}}}});
    EXPECT_FALSE(verifier_.Holds());
    EXPECT_DOUBLE_EQ(verifier_.GetMaxRhsDeviation(), 1.0);
    auto const& highlights = verifier_.GetHighlights();
    ASSERT_EQ(highlights.size(), 2);
    Cluster const all_rows{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    ExpectHighlight(highlights[0], 0, all_rows, {}, {{1, 3, 4, 9, 11}, {2, 5, 7, 8, 10}, {0, 6}});
    ExpectHighlight(highlights[1], 1, all_rows, all_rows, {});

    Verify({{kCity}, {kZip}, {{{kAbsentCity}, {kWildcard}}}});
    EXPECT_FALSE(verifier_.Holds());
    EXPECT_EQ(verifier_.GetLhsCoverage(), 0);
    EXPECT_EQ(verifier_.GetMinPatternInclusion(), 0);
    EXPECT_DOUBLE_EQ(verifier_.GetMaxRhsDeviation(), 0.0);
    EXPECT_TRUE(verifier_.GetHighlights().empty());

    Verify({{kCity}, {kZip}, {{{kGaithersburg}, {kWildcard}}}});
    EXPECT_TRUE(verifier_.Holds());
    EXPECT_EQ(verifier_.GetLhsCoverage(), 5);
    EXPECT_DOUBLE_EQ(verifier_.GetMaxRhsDeviation(), 0.0);
    EXPECT_TRUE(verifier_.GetHighlights().empty());
}

TEST_F(PatternFDVerifierTest, RejectsAmbiguousLhsOnlyWhenEnabled) {
    PatternFD const rule{{kZip}, {kCity}, {{{Pattern(R"(<\D+>\D*)")}, {kWildcard}}}};
    Verify(rule);
    EXPECT_DOUBLE_EQ(verifier_.GetMaxRhsDeviation(), 1.0 / 12);
    EXPECT_THROW(Verify(rule, {{kCheckCaptureAmbiguity, true}}), config::ConfigurationError);
    EXPECT_TRUE(verifier_.GetHighlights().empty());
}

TEST_F(PatternFDVerifierTest, ChecksEntireRhsColumnEvenOutsideLhsMatches) {
    PatternFD const rule{{kCity},
                         {kLicenseNumber, kZip},
                         {{{kGermantown}, {kWildcard, kWildcard}},
                          {{kGaithersburg}, {kWildcard, Pattern(R"(2090<\D*>\D*)")}}}};
    EXPECT_THROW(Verify(rule, {{kCheckCaptureAmbiguity, true}}), config::ConfigurationError);
}

TEST_F(PatternFDVerifierTest, RejectsInvalidConfiguration) {
    TableauRow const row{{kWildcard}, {kWildcard}};
    PatternFD const invalid_rules[] = {
            {{5}, {kCity}, {row}},
            {{kCity}, {kCity}, {row}},
            {{kCity, kCity}, {kZip}, {{{kWildcard, kWildcard}, {kWildcard}}}},
            {{kCity}, {kZip, kZip}, {{{kWildcard}, {kWildcard, kWildcard}}}},
            {{kCity}, {}, {{{kWildcard}, {}}}},
            {{kCity}, {kZip}, {}},
            {{kCity, kLicenseNumber}, {kZip}, {row}},
            {{kCity}, {kZip, kLicenseNumber}, {row}},
    };
    for (auto const& rule : invalid_rules) {
        SCOPED_TRACE(rule.ToString());
        EXPECT_THROW(verifier_.SetOption(kPatternFDRule, rule), config::ConfigurationError);
    }
    for (auto name : {kMinPatternFDCoverage, kMinPatternInclusion}) {
        SCOPED_TRACE(name);
        EXPECT_THROW(verifier_.SetOption(name, 0u), config::ConfigurationError);
        EXPECT_THROW(verifier_.SetOption(name, 13u), config::ConfigurationError);
    }
    for (double value : {-0.1, 1.1, std::numeric_limits<double>::quiet_NaN()}) {
        SCOPED_TRACE(value);
        EXPECT_THROW(verifier_.SetOption(kMaxRhsDeviation, value), config::ConfigurationError);
    }
}

TEST(PatternFDVerifierLoadTest, RejectsTableWithoutRecords) {
    PatternFDVerifier verifier;
    EXPECT_THROW(algos::LoadAlgorithmData(verifier, {{kCsvConfig, kIndTestEmpty}}),
                 std::runtime_error);
}

}  // namespace
}  // namespace tests
