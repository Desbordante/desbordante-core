#include "core/algorithms/pattern_fd/parser/pattern_parser.h"

#include <charconv>
#include <cstdint>
#include <utility>

#include "core/algorithms/pattern_fd/pattern_util.h"
#include "core/util/static_map.h"

namespace algos::pattern_fd::detail {
namespace {

constexpr std::string_view kDelimiters = "<>";
constexpr std::string_view kReservedOperators = "*+{}&";
constexpr std::string_view kEscapableCharacters = R"(\\<>&*+{}().?[]|^$ )";

std::string_view ReadPart(std::string_view& text) noexcept {
    size_t length = 0;
    while (length < text.size() && kDelimiters.find(text[length]) == std::string_view::npos) {
        length += text[length] == '\\' && length + 1 < text.size() ? 2 : 1;
    }
    auto const part = text.substr(0, length);
    text.remove_prefix(length);
    return part;
}

Symbol ReadSymbol(std::string_view& text) {
    static constexpr util::StaticMap<std::string_view, CharacterClass, 5> kClasses{
            {{{"LU", CharacterClass::kUpper},
              {"LL", CharacterClass::kLower},
              {"D", CharacterClass::kDigit},
              {"A", CharacterClass::kAny},
              {"S", CharacterClass::kSymbol}}}};

    if (text.starts_with('\\')) {
        text.remove_prefix(1);
        auto const name = text.substr(0, text.starts_with('L') ? 2 : 1);
        if (auto const* type = kClasses.Find(name)) {
            text.remove_prefix(name.size());
            return {*type};
        }
        if (text.empty() || kEscapableCharacters.find(text.front()) == std::string_view::npos) {
            InvalidPattern("unknown or incomplete escape sequence");
        }
    } else if (kDelimiters.find(text.front()) != std::string_view::npos ||
               kReservedOperators.find(text.front()) != std::string_view::npos ||
               text.starts_with(')')) {
        InvalidPattern("unexpected delimiter or operator");
    } else if (text.starts_with('(')) {
        InvalidPattern("nested repetition groups are not supported");
    }

    char const literal = text.front();
    text.remove_prefix(1);
    return {CharacterClass::kLiteral, literal};
}

Repetition ReadRepetition(std::string_view& text) {
    if (text.starts_with('*') || text.starts_with('+')) {
        auto const minimum = text.front() == '+' ? 1u : 0u;
        text.remove_prefix(1);
        return {minimum, true};
    }
    if (!text.starts_with('{')) return {};
    size_t const closing = text.find('}');
    if (closing == std::string_view::npos) InvalidPattern("unclosed repetition count");

    size_t count;
    auto const end = text.data() + closing;
    auto const [next, error] = std::from_chars(text.data() + 1, end, count);
    if (error != std::errc{} || next != end) {
        InvalidPattern("expected a nonnegative integer repetition count");
    }
    if (!std::in_range<std::intmax_t>(count)) InvalidPattern("repetition count is too large");
    text.remove_prefix(closing + 1);
    return {count, false};
}

Group ReadGroup(std::string_view& text) {
    text.remove_prefix(1);
    if (text.starts_with(')')) InvalidPattern("empty repetition group");

    Group group;
    bool has_variable_repeat = false;
    while (!text.starts_with(')')) {
        if (text.empty()) InvalidPattern("unclosed repetition group");
        auto const symbol = ReadSymbol(text);
        auto const repeat = ReadRepetition(text);
        if (repeat.IsZero()) continue;
        has_variable_repeat |= repeat.unbounded;
        group.atoms.push_back({symbol, repeat});
    }
    text.remove_prefix(1);
    group.repeat = ReadRepetition(text);
    if (group.repeat.unbounded && has_variable_repeat) {
        InvalidPattern("nested variable repetitions are not supported");
    }
    return group;
}

void ParseSequence(std::string_view text, std::vector<Group>& groups) {
    Group sequence;
    while (!text.empty()) {
        if (text.starts_with('(')) {
            auto group = ReadGroup(text);
            if (group.atoms.empty() || group.repeat.IsZero()) continue;
            if (!sequence.atoms.empty()) groups.push_back(std::exchange(sequence, {}));
            groups.push_back(std::move(group));
            continue;
        }

        auto const symbol = ReadSymbol(text);
        auto const repeat = ReadRepetition(text);
        if (repeat.IsZero()) continue;
        if (repeat.minimum == 0 && !sequence.atoms.empty()) {
            auto const& previous = sequence.atoms.back();
            if (previous.repeat.minimum == 0 && previous.symbol == symbol) continue;
        }
        sequence.atoms.push_back({symbol, repeat});
    }
    if (!sequence.atoms.empty()) groups.push_back(std::move(sequence));
}

}  // namespace

ParsedPattern ParsePattern(std::string_view expression) {
    auto const head = ReadPart(expression);
    if (!expression.starts_with('<')) {
        InvalidPattern("expected a constrained part delimited by '<' and '>'");
    }
    expression.remove_prefix(1);
    auto const capture = ReadPart(expression);
    if (!expression.starts_with('>')) InvalidPattern("expected '>' after constrained part");
    expression.remove_prefix(1);

    ParsedPattern pattern;
    ParseSequence(head, pattern.groups);
    pattern.capture_begin = pattern.groups.size();
    ParseSequence(capture, pattern.groups);
    pattern.capture_end = pattern.groups.size();
    ParseSequence(expression, pattern.groups);
    return pattern;
}

}  // namespace algos::pattern_fd::detail
