#include "core/algorithms/pattern_fd/model/pattern_fd.h"

namespace algos::pattern_fd {

namespace {
std::string Join(auto const& values, auto format) {
    std::string result;
    for (auto const& value : values) {
        if (!result.empty()) result += ", ";
        result += format(value);
    }
    return result;
}
}  // namespace

std::string TableauRow::ToString() const {
    auto format = [](Pattern const& pattern) { return pattern.ToString(); };
    return "(" + Join(lhs, format) + " || " + Join(rhs, format) + ")";
}

std::string PatternFD::ToString() const {
    auto format = [](auto index) { return std::to_string(index); };
    auto result = "[" + Join(lhs_indices, format) + "] -> [" + Join(rhs_indices, format) + "]";
    for (auto const& row : tableau) result += "\n" + row.ToString();
    return result;
}

}  // namespace algos::pattern_fd
