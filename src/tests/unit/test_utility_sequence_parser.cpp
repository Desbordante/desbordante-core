#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "core/parser/utilitysequence_parser/file_utility_sequence_parser.h"
#include "tests/common/all_sequence_paths.h"

namespace tests {

namespace {

void ExpectEventSet(model::TimedUtilityEventSet const& actual, model::Timestamp timestamp,
                    model::Utility total_utility,
                    std::vector<model::UtilityEvent> const& expected_events) {
    EXPECT_EQ(actual.GetTimestamp(), timestamp);
    EXPECT_EQ(actual.GetTotalUtility(), total_utility);
    ASSERT_EQ(actual.GetUtilityEvents().size(), expected_events.size());
    for (size_t i = 0; i < expected_events.size(); ++i) {
        EXPECT_EQ(actual.GetUtilityEvents()[i].first, expected_events[i].first);
        EXPECT_EQ(actual.GetUtilityEvents()[i].second, expected_events[i].second);
    }
}

std::vector<model::TimedUtilityEventSet> ParseAll(std::filesystem::path const& path) {
    parser::FileUtilitySequenceParser parser(path);
    std::vector<model::TimedUtilityEventSet> records;
    while (parser.HasNext()) {
        records.push_back(parser.GetNext());
    }
    return records;
}

}  // namespace

TEST(FileUtilitySequenceParserTest, ValidFile) {
    auto records = ParseAll(kHuespanBaselinePath);
    ASSERT_EQ(records.size(), 5U);

    ExpectEventSet(records[0], 1, 2, {{1, 2}});
    ExpectEventSet(records[1], 2, 4, {{2, 2}, {4, 2}});
    ExpectEventSet(records[2], 3, 6, {{2, 3}, {3, 3}});
    ExpectEventSet(records[3], 4, 7, {{1, 4}, {3, 3}});
    ExpectEventSet(records[4], 5, 2, {{4, 2}});
}

TEST(FileUtilitySequenceParserTest, InvalidSequence) {
    parser::FileUtilitySequenceParser parser(kHuespanInvalidSequencePath);
    EXPECT_NO_THROW(parser.GetNext());
    EXPECT_NO_THROW(parser.GetNext());
    EXPECT_THROW(parser.GetNext(), std::runtime_error);
}

TEST(FileUtilitySequenceParserTest, InvalidUtilities) {
    parser::FileUtilitySequenceParser parser(kHuespanInvalidUtilitiesPath);
    EXPECT_NO_THROW(parser.GetNext());
    EXPECT_NO_THROW(parser.GetNext());
    EXPECT_NO_THROW(parser.GetNext());
    EXPECT_THROW(parser.GetNext(), std::runtime_error);
}

TEST(FileUtilitySequenceParserTest, InvalidTotalUtility) {
    parser::FileUtilitySequenceParser parser(kHuespanInvalidTotalUtilityPath);
    try {
        parser.GetNext();
        parser.GetNext();
        parser.GetNext();
        parser.GetNext();
        FAIL() << "Expected std::runtime_error";
    } catch (std::runtime_error const& e) {
        std::string const message = e.what();
        EXPECT_NE(message.find("Line 4"), std::string::npos);
        EXPECT_NE(message.find("total utility"), std::string::npos);
    }
}

TEST(FileUtilitySequenceParserTest, NoMoreRecordsThrow) {
    parser::FileUtilitySequenceParser parser(kHuespanBaselinePath);
    while (parser.HasNext()) {
        parser.GetNext();
    }
    EXPECT_THROW(parser.GetNext(), std::runtime_error);
}

}  // namespace tests
