#pragma once

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "core/algorithms/pattern_fd/model/compiled_pattern.h"

namespace algos::pattern_fd {

class Pattern {
private:
    std::shared_ptr<CompiledPattern const> compiled_;

    Pattern() = default;

public:
    explicit Pattern(std::string expression)
        : compiled_(std::make_shared<CompiledPattern>(std::move(expression))) {}

    static Pattern Wildcard() noexcept {
        return Pattern{};
    }

    std::optional<std::string_view> GetExpression() const noexcept {
        if (!compiled_) return std::nullopt;
        return compiled_->GetExpression();
    }

    std::string ToString() const {
        return std::string(GetExpression().value_or("⊥"));
    }

    bool operator==(Pattern const& other) const noexcept {
        return GetExpression() == other.GetExpression();
    }

    bool IsAmbiguous() const;
    bool IsAmbiguousFor(std::string_view value) const;

    std::optional<std::string_view> Apply(std::string_view value) const;
};

}  // namespace algos::pattern_fd
