#pragma once

#include <string_view>

#include "core/algorithms/pattern_fd/parser/pattern_parser.h"

namespace algos::pattern_fd::detail {

bool IsAmbiguous(ParsedPattern const& pattern);
bool IsAmbiguousFor(ParsedPattern const& pattern, std::string_view value);

}  // namespace algos::pattern_fd::detail
