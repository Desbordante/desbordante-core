#include "core/algorithms/pattern_fd/validation/functionality.h"

#include <map>
#include <utility>
#include <vector>

#include "core/algorithms/pattern_fd/validation/delay.h"

namespace algos::pattern_fd::detail {

bool IsFunctional(PatternTransducer const& transducer) {
    using SquareState = std::pair<State, State>;
    DelayValue const empty_delay = Delay{};
    std::map<SquareState, DelayValue> state_values;
    std::vector<SquareState> pending;
    auto visit = [&](SquareState state, DelayValue const& value) {
        auto [it, inserted] = state_values.try_emplace(state, value);
        if (!inserted) {
            if (!it->second || it->second == value) return;
            it->second.reset();
        }
        pending.push_back(state);
    };

    visit({}, empty_delay);
    while (!pending.empty()) {
        auto const [left, right] = pending.back();
        pending.pop_back();
        auto const& value = state_values.at({left, right});
        auto const* left_label = transducer.GetInputLabel(left);
        auto const* right_label = transducer.GetInputLabel(right);
        if (!left_label && !right_label && value != empty_delay) return false;

        if (auto next = transducer.EpsilonTransition(left)) visit({*next, right}, value);
        if (auto next = transducer.EpsilonTransition(right)) visit({left, *next}, value);
        if (!left_label || !right_label) continue;

        auto const input = IntersectSymbols(*left_label, *right_label);
        if (!input) continue;
        auto const next_value = UpdateDelay(value, *input, transducer.ProducesOutput(left),
                                            transducer.ProducesOutput(right));
        visit({transducer.Consume(left), transducer.Consume(right)}, next_value);
    }
    return true;
}

}  // namespace algos::pattern_fd::detail
