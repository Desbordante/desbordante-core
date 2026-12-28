#include "core/algorithms/pattern_fd/model/pattern_translator.h"

#include <span>
#include <string_view>

namespace algos::pattern_fd::detail {
namespace {

constexpr std::string_view kRegexSpecialCharacters = R"(\*+{}().?[]|^$)";

void AppendRepetition(std::string& regex, Repetition repeat) {
    if (repeat.unbounded) {
        regex += repeat.minimum == 0 ? '*' : '+';
    } else if (repeat.minimum > 1) {
        regex += '{' + std::to_string(repeat.minimum) + '}';
    }
}

void AppendAtom(std::string& regex, Atom const& atom) {
    auto const& [symbol, repeat] = atom;
    if (symbol.type == CharacterClass::kLiteral) {
        auto const c = symbol.literal;
        if (kRegexSpecialCharacters.find(c) != std::string_view::npos) regex += '\\';
        regex += c;
    } else if (symbol.type == CharacterClass::kAny) {
        regex += R"([\s\S])";
    } else if (symbol.type == CharacterClass::kSymbol) {
        regex += "[^A-Za-z0-9]";
    } else if (symbol.type == CharacterClass::kUpper) {
        regex += "[A-Z]";
    } else if (symbol.type == CharacterClass::kLower) {
        regex += "[a-z]";
    } else {
        regex += "[0-9]";
    }
    AppendRepetition(regex, repeat);
}

void AppendSequence(std::string& regex, std::span<Group const> groups) {
    for (auto const& group : groups) {
        bool const repeated = group.repeat.unbounded || group.repeat.minimum > 1;
        if (repeated) regex += "(?:";
        for (auto const& atom : group.atoms) AppendAtom(regex, atom);
        if (repeated) {
            regex += ')';
            AppendRepetition(regex, group.repeat);
        }
    }
}

}  // namespace

std::string TranslatePattern(ParsedPattern const& pattern) {
    std::string regex;
    AppendSequence(regex, pattern.Before());
    regex += '(';
    AppendSequence(regex, pattern.Capture());
    regex += ')';
    AppendSequence(regex, pattern.After());
    return regex;
}

}  // namespace algos::pattern_fd::detail
