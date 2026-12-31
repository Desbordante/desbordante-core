#pragma once

#include <compare>
#include <cstddef>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

#include "core/model/table/column.h"
#include "core/util/export.h"

namespace algos::rfd {

struct DESBORDANTE_EXPORT RFD {
    std::vector<std::size_t> lhs_indices;
    std::size_t rhs_index = 0;
    double support = 0.0;
    double confidence = 0.0;

    std::shared_ptr<RelationalSchema const> schema = nullptr;

    auto Key() const {
        return std::tie(lhs_indices, rhs_index);
    }

    auto operator<=>(const RFD& o) const {
        return Key() <=> o.Key();
    }

    bool operator==(const RFD& o) const {
        return Key() == o.Key();
    }

    [[nodiscard]] std::string ToString() const;
};

}  // namespace algos::rfd
