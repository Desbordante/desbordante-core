#pragma once

#include <string>
#include <vector>

#include "core/algorithms/pattern_fd/model/pattern.h"
#include "core/config/indices/type.h"

namespace algos::pattern_fd {

struct TableauRow {
    std::vector<Pattern> lhs;
    std::vector<Pattern> rhs;

    std::string ToString() const;
    bool operator==(TableauRow const&) const = default;
};

struct PatternFD {
    config::IndicesType lhs_indices;
    config::IndicesType rhs_indices;
    std::vector<TableauRow> tableau;

    std::string ToString() const;
    bool operator==(PatternFD const&) const = default;
};

}  // namespace algos::pattern_fd
