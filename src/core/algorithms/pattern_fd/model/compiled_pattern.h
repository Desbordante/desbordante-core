#pragma once

#include <optional>
#include <string>
#include <string_view>

#include <boost/regex.hpp>

#include "core/algorithms/pattern_fd/parser/pattern_parser.h"

namespace algos::pattern_fd {

struct CompiledPattern {
    explicit CompiledPattern(std::string expression);
    std::optional<std::string_view> Apply(std::string_view value) const;

    detail::ParsedPattern const& GetParsedPattern() const noexcept {
        return parsed_;
    }

    std::string const& GetExpression() const noexcept {
        return expression_;
    }

private:
    std::string expression_;
    detail::ParsedPattern parsed_;
    boost::regex capture_regex_;
};

}  // namespace algos::pattern_fd
