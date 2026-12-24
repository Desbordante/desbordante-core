#pragma once

#include <string>

#include "core/algorithms/pattern_fd/parser/pattern_parser.h"

namespace algos::pattern_fd::detail {

std::string TranslatePattern(ParsedPattern const& pattern);

}  // namespace algos::pattern_fd::detail
