#pragma once

#include <cstddef>
#include <utility>
#include <vector>

#include "core/model/table/tuple_index.h"

namespace algos::pattern_fd {

class Highlight {
public:
    using Cluster = std::vector<model::TupleIndex>;

private:
    size_t tableau_row_;
    Cluster cluster_;
    Cluster unmatched_rows_;
    std::vector<Cluster> violating_groups_;

public:
    Highlight(size_t tableau_row, Cluster cluster, Cluster unmatched_rows,
              std::vector<Cluster> violating_groups) noexcept
        : tableau_row_(tableau_row),
          cluster_(std::move(cluster)),
          unmatched_rows_(std::move(unmatched_rows)),
          violating_groups_(std::move(violating_groups)) {}

    size_t GetTableauRow() const noexcept {
        return tableau_row_;
    }

    Cluster const& GetCluster() const noexcept {
        return cluster_;
    }

    Cluster const& GetUnmatchedRows() const noexcept {
        return unmatched_rows_;
    }

    std::vector<Cluster> const& GetViolatingGroups() const noexcept {
        return violating_groups_;
    }
};

}  // namespace algos::pattern_fd
