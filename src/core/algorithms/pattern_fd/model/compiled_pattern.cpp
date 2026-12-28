#include "core/algorithms/pattern_fd/model/compiled_pattern.h"

#include <utility>

#include "core/algorithms/pattern_fd/model/pattern_translator.h"
#include "core/algorithms/pattern_fd/pattern_util.h"

namespace algos::pattern_fd {

CompiledPattern::CompiledPattern(std::string expression)
    : expression_(std::move(expression)), parsed_(detail::ParsePattern(expression_)) {
    try {
        capture_regex_.assign(detail::TranslatePattern(parsed_));
    } catch (boost::regex_error const& error) {
        InvalidPattern(error.what());
    }
}

std::optional<std::string_view> CompiledPattern::Apply(std::string_view value) const {
    boost::match_results<std::string_view::const_iterator> match;
    if (!boost::regex_match(value.begin(), value.end(), match, capture_regex_)) {
        return std::nullopt;
    }
    return value.substr(match.position(1), match.length(1));
}

}  // namespace algos::pattern_fd
