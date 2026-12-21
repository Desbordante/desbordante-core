#include "file_utility_sequence_parser.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <boost/algorithm/string/classification.hpp>
#include <boost/algorithm/string/constants.hpp>
#include <boost/algorithm/string/split.hpp>

#include "core/model/sequence/timestamp.h"
#include "core/model/utility_sequence/utility_event.h"
#include "core/model/utility_sequence/utility_event_set.h"

namespace parser {

namespace {

std::string Trim(std::string const& str) {
    auto is_not_space = [](unsigned char ch) { return !std::isspace(ch); };
    auto begin = std::find_if(str.begin(), str.end(), is_not_space);
    auto end = std::find_if(str.rbegin(), str.rend(), is_not_space).base();
    if (begin >= end) return {};
    return std::string(begin, end);
}

uint64_t ParseUnsigned(std::string const& token, std::string_view what) {
    if (token.empty() || token.front() == '-') {
        throw std::runtime_error("Invalid " + std::string(what) + " value: \"" + token + "\"");
    }

    size_t parsed_chars = 0;
    uint64_t value = 0;
    try {
        value = std::stoull(token, &parsed_chars);
    } catch (std::exception const&) {
        throw std::runtime_error("Invalid " + std::string(what) + " value: \"" + token + "\"");
    }

    if (parsed_chars != token.size()) {
        throw std::runtime_error("Invalid " + std::string(what) + " value: \"" + token + "\"");
    }
    return value;
}

void SplitByWhitespace(std::string const& str, std::vector<std::string>& tokens) {
    boost::split(tokens, str, boost::is_space(), boost::token_compress_on);
    std::erase_if(tokens, [](std::string const& token) { return token.empty(); });
}

}  // namespace

FileUtilitySequenceParser::FileUtilitySequenceParser(std::filesystem::path path)
    : path_(std::move(path)) {
    file_.open(path_);
    if (!file_.is_open()) {
        throw std::runtime_error("Could not open file: " + path_.string());
    }
    current_line_number_ = 0;
    has_buffered_line_ = false;
    current_line_.clear();
}

bool FileUtilitySequenceParser::PeekNextLine() {
    if (has_buffered_line_) return true;
    while (std::getline(file_, current_line_)) {
        auto it = std::find_if(current_line_.begin(), current_line_.end(),
                               [](unsigned char ch) { return !std::isspace(ch); });
        if (it != current_line_.end()) {
            has_buffered_line_ = true;
            return true;
        }
    }
    return false;
}

bool FileUtilitySequenceParser::HasNext() {
    return PeekNextLine();
}

model::TimedUtilityEventSet FileUtilitySequenceParser::GetNext() {
    if (!has_buffered_line_) {
        if (!PeekNextLine()) {
            throw std::runtime_error("No more records.");
        }
    }

    size_t const line_number = current_line_number_ + 1;

    std::vector<std::string> fields;
    boost::split(fields, current_line_, boost::is_any_of(":"));
    if (fields.size() != 3) {
        throw std::runtime_error("Line " + std::to_string(line_number) +
                                 ": expected 3 ':'-separated fields, got " +
                                 std::to_string(fields.size()));
    }

    std::vector<std::string> event_tokens;
    std::vector<std::string> utility_tokens;
    SplitByWhitespace(fields[0], event_tokens);
    SplitByWhitespace(fields[2], utility_tokens);

    if (event_tokens.size() != utility_tokens.size()) {
        throw std::runtime_error("Line " + std::to_string(line_number) + ": " +
                                 std::to_string(event_tokens.size()) + " events but " +
                                 std::to_string(utility_tokens.size()) + " utilities");
    }

    std::vector<model::UtilityEvent> utility_events;
    utility_events.reserve(event_tokens.size());
    model::Utility sum_utility = 0;
    for (size_t i = 0; i < event_tokens.size(); ++i) {
        model::Event const event = ParseUnsigned(event_tokens[i], "event");
        model::Utility const utility = ParseUnsigned(utility_tokens[i], "utility");
        sum_utility += utility;
        utility_events.emplace_back(event, utility);
    }

    model::Utility const total_utility = ParseUnsigned(Trim(fields[1]), "total utility");
    if (total_utility != sum_utility) {
        throw std::runtime_error("Line " + std::to_string(line_number) + ": total utility " +
                                 std::to_string(total_utility) +
                                 " does not match sum of utilities " + std::to_string(sum_utility));
    }
    model::Timestamp const timestamp = line_number;

    ++current_line_number_;
    has_buffered_line_ = false;
    current_line_.clear();

    return model::TimedUtilityEventSet(std::move(utility_events), total_utility, timestamp);
}

}  // namespace parser
