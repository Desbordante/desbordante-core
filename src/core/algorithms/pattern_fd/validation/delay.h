#pragma once

#include <optional>
#include <string>

#include "core/algorithms/pattern_fd/parser/pattern_parser.h"

namespace algos::pattern_fd::detail {

struct Delay {
    std::string left;
    std::string right;

    bool operator==(Delay const&) const = default;
};

using DelayValue = std::optional<Delay>;

DelayValue UpdateDelay(DelayValue const& current, Symbol input, bool output_left,
                       bool output_right);

}  // namespace algos::pattern_fd::detail
