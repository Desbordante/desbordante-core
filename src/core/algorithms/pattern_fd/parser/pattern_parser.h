#pragma once

#include <cstddef>
#include <span>
#include <string_view>
#include <vector>

namespace algos::pattern_fd::detail {

enum class CharacterClass { kUpper, kLower, kDigit, kSymbol, kAny, kLiteral };

struct Symbol {
    CharacterClass type;
    char literal = 0;

    bool operator==(Symbol const&) const = default;
};

struct Repetition {
    std::size_t minimum = 1;
    bool unbounded = false;

    bool IsZero() const {
        return !unbounded && minimum == 0;
    }
};

struct Atom {
    Symbol symbol;
    Repetition repeat;
};

struct Group {
    std::vector<Atom> atoms;
    Repetition repeat;
};

struct ParsedPattern {
    std::vector<Group> groups;
    std::size_t capture_begin = 0;
    std::size_t capture_end = 0;

    bool Captures(std::size_t group) const noexcept {
        return group >= capture_begin && group < capture_end;
    }

    std::span<Group const> Before() const {
        return std::span(groups).first(capture_begin);
    }

    std::span<Group const> Capture() const {
        return std::span(groups).subspan(capture_begin, capture_end - capture_begin);
    }

    std::span<Group const> After() const {
        return std::span(groups).subspan(capture_end);
    }
};

ParsedPattern ParsePattern(std::string_view expression);

}  // namespace algos::pattern_fd::detail
