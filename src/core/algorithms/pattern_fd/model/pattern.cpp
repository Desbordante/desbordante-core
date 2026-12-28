#include "core/algorithms/pattern_fd/model/pattern.h"

#include "core/algorithms/pattern_fd/validation/capture_validation.h"

namespace algos::pattern_fd {

bool Pattern::IsAmbiguous() const {
    return compiled_ && detail::IsAmbiguous(compiled_->GetParsedPattern());
}

bool Pattern::IsAmbiguousFor(std::string_view value) const {
    return compiled_ && detail::IsAmbiguousFor(compiled_->GetParsedPattern(), value);
}

std::optional<std::string_view> Pattern::Apply(std::string_view value) const {
    if (!compiled_) return value;
    return compiled_->Apply(value);
}

}  // namespace algos::pattern_fd
