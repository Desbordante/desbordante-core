#pragma once

#include <compare>
#include <cstddef>
#include <optional>

#include "core/algorithms/pattern_fd/parser/pattern_parser.h"

namespace algos::pattern_fd::detail {

struct State {
    std::size_t group = 0;
    std::size_t group_count = 0;
    std::size_t atom = 0;
    std::size_t atom_count = 0;

    auto operator<=>(State const&) const = default;
};

class PatternTransducer {
private:
    ParsedPattern const& pattern_;

public:
    explicit PatternTransducer(ParsedPattern const& pattern) : pattern_(pattern) {}

    State GetFinalState() const noexcept {
        return State{pattern_.groups.size()};
    }

    Symbol const* GetInputLabel(State const& state) const noexcept {
        if (state.group == pattern_.groups.size()) return nullptr;
        return &pattern_.groups[state.group].atoms[state.atom].symbol;
    }

    bool ProducesOutput(State const& state) const noexcept {
        return pattern_.Captures(state.group);
    }

    State Consume(State state) const;
    std::optional<State> EpsilonTransition(State const& state) const;
};

bool Matches(Symbol symbol, char c);
std::optional<Symbol> IntersectSymbols(Symbol left, Symbol right);

}  // namespace algos::pattern_fd::detail
