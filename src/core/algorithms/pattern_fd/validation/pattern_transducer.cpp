#include "core/algorithms/pattern_fd/validation/pattern_transducer.h"

namespace algos::pattern_fd::detail {
namespace {

CharacterClass Classify(char c) {
    if (c >= 'A' && c <= 'Z') return CharacterClass::kUpper;
    if (c >= 'a' && c <= 'z') return CharacterClass::kLower;
    if (c >= '0' && c <= '9') return CharacterClass::kDigit;
    return CharacterClass::kSymbol;
}

bool CanStop(Repetition repeat, std::size_t count) {
    return repeat.unbounded && count == repeat.minimum;
}

bool AdvanceRepeat(Repetition repeat, std::size_t& count) {
    if (repeat.unbounded) {
        count = repeat.minimum;
        return false;
    }
    return ++count == repeat.minimum;
}

State AfterAtom(Group const& group, State state) {
    state.atom_count = 0;
    if (++state.atom < group.atoms.size()) return state;

    state.atom = 0;
    if (AdvanceRepeat(group.repeat, state.group_count)) return State{state.group + 1};
    return state;
}

}  // namespace

State PatternTransducer::Consume(State state) const {
    auto const& group = pattern_.groups[state.group];
    if (AdvanceRepeat(group.atoms[state.atom].repeat, state.atom_count)) {
        return AfterAtom(group, state);
    }
    return state;
}

std::optional<State> PatternTransducer::EpsilonTransition(State const& state) const {
    if (state.group == pattern_.groups.size()) return std::nullopt;
    auto const& group = pattern_.groups[state.group];
    if (CanStop(group.atoms[state.atom].repeat, state.atom_count)) return AfterAtom(group, state);
    if (state.atom == 0 && state.atom_count == 0 && CanStop(group.repeat, state.group_count)) {
        return State{state.group + 1};
    }
    return std::nullopt;
}

bool Matches(Symbol symbol, char c) {
    if (symbol.type == CharacterClass::kLiteral) return symbol.literal == c;
    return symbol.type == CharacterClass::kAny || symbol.type == Classify(c);
}

std::optional<Symbol> IntersectSymbols(Symbol left, Symbol right) {
    if (left.type == CharacterClass::kLiteral) {
        return Matches(right, left.literal) ? std::optional{left} : std::nullopt;
    }
    if (right.type == CharacterClass::kLiteral) {
        return Matches(left, right.literal) ? std::optional{right} : std::nullopt;
    }
    if (left.type == CharacterClass::kAny) return right;
    if (left.type == right.type || right.type == CharacterClass::kAny) return left;
    return std::nullopt;
}

}  // namespace algos::pattern_fd::detail
