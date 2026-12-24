#include "core/algorithms/pattern_fd/validation/delay.h"

namespace algos::pattern_fd::detail {

DelayValue UpdateDelay(DelayValue const& current, Symbol input, bool output_left,
                       bool output_right) {
    if (!current || (!output_left && !output_right)) return current;
    if (output_left && output_right && *current == Delay{}) return current;
    if (input.type != CharacterClass::kLiteral) return std::nullopt;

    auto [left, right] = *current;
    if (output_left) left += input.literal;
    if (output_right) right += input.literal;

    if (left.starts_with(right)) return Delay{left.substr(right.size()), {}};
    if (right.starts_with(left)) return Delay{{}, right.substr(left.size())};
    return std::nullopt;
}

}  // namespace algos::pattern_fd::detail
