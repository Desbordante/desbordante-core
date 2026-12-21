#include "core/algorithms/pattern_fd/validation/capture_validation.h"

#include <algorithm>
#include <map>
#include <optional>
#include <span>
#include <string_view>
#include <utility>

#include "core/algorithms/pattern_fd/validation/functionality.h"
#include "core/algorithms/pattern_fd/validation/pattern_transducer.h"

namespace algos::pattern_fd::detail {
namespace {

bool HasVariableWidth(std::span<Group const> groups) {
    for (auto const& group : groups) {
        if (group.repeat.unbounded) return true;
        for (auto const& atom : group.atoms) {
            if (atom.repeat.unbounded) return true;
        }
    }
    return false;
}

bool IsLiteral(std::span<Group const> groups) {
    return std::ranges::all_of(groups, [](Group const& group) {
        return std::ranges::all_of(group.atoms, [](Atom const& atom) {
            return atom.symbol.type == CharacterClass::kLiteral;
        });
    });
}

bool IsTriviallyFunctional(ParsedPattern const& pattern) {
    bool const variable_capture = HasVariableWidth(pattern.Capture());
    if (!variable_capture && IsLiteral(pattern.Capture())) return true;
    bool const variable_before = HasVariableWidth(pattern.Before());
    bool const variable_after = HasVariableWidth(pattern.After());
    return variable_before + variable_capture + variable_after <= 1;
}

using Capture = std::optional<std::string_view>;
using StateOutputs = std::map<State, Capture>;

void AddEpsilonClosure(PatternTransducer const& transducer, StateOutputs& outputs, State state,
                       Capture capture) {
    while (true) {
        auto [it, inserted] = outputs.try_emplace(state, capture);
        if (!inserted) {
            if (!it->second || it->second == capture) return;
            it->second.reset();
        }

        auto const next = transducer.EpsilonTransition(state);
        if (!next) return;
        capture = it->second;
        state = *next;
    }
}

}  // namespace

bool IsAmbiguous(ParsedPattern const& pattern) {
    if (IsTriviallyFunctional(pattern)) return false;
    return !IsFunctional(PatternTransducer{pattern});
}

bool IsAmbiguousFor(ParsedPattern const& pattern, std::string_view value) {
    if (IsTriviallyFunctional(pattern)) return false;

    PatternTransducer const transducer(pattern);
    StateOutputs current;
    AddEpsilonClosure(transducer, current, {}, std::string_view{});
    for (size_t i = 0; i < value.size(); ++i) {
        StateOutputs next;
        for (auto const& [state, capture] : current) {
            auto const* label = transducer.GetInputLabel(state);
            if (!label || !Matches(*label, value[i])) continue;
            auto output = capture;
            if (transducer.ProducesOutput(state) && output) {
                output = value.substr(i - output->size(), output->size() + 1);
            }
            AddEpsilonClosure(transducer, next, transducer.Consume(state), output);
        }
        if (next.empty()) return false;
        current = std::move(next);
    }
    auto const accepted = current.find(transducer.GetFinalState());
    return accepted != current.end() && !accepted->second;
}

}  // namespace algos::pattern_fd::detail
