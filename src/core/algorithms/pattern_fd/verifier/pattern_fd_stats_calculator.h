#pragma once

#include <map>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

#include "core/algorithms/pattern_fd/model/pattern_fd.h"
#include "core/algorithms/pattern_fd/verifier/highlight.h"
#include "core/model/table/column_encoded_relation_data.h"

namespace algos::pattern_fd {

class PatternFDStatsCalculator {
private:
    using Cluster = Highlight::Cluster;
    using CaptureTuple = std::vector<std::string_view>;
    using Clusters = std::map<CaptureTuple, Cluster>;

    std::shared_ptr<model::ColumnEncodedRelationData const> relation_;
    PatternFD rule_;

    size_t lhs_coverage_ = 0;
    size_t min_pattern_inclusion_ = 0;
    double max_rhs_deviation_ = 0.0;
    std::vector<Highlight> highlights_;

    std::optional<CaptureTuple> MatchTuple(config::IndicesType const& indices,
                                           std::vector<Pattern> const& patterns,
                                           model::TupleIndex row) const;
    Clusters BuildLhsClusters(size_t tableau_row, std::vector<bool>& covered_rows) const;
    size_t CheckRhs(size_t tableau_row, Cluster cluster, std::vector<Highlight>& highlights) const;

public:
    PatternFDStatsCalculator() = default;

    PatternFDStatsCalculator(std::shared_ptr<model::ColumnEncodedRelationData const> relation,
                             PatternFD rule) noexcept
        : relation_(std::move(relation)), rule_(std::move(rule)) {}

    void CalculateStatistics();

    void ResetState() noexcept {
        lhs_coverage_ = 0;
        min_pattern_inclusion_ = 0;
        max_rhs_deviation_ = 0.0;
        highlights_.clear();
    }

    size_t GetLhsCoverage() const noexcept {
        return lhs_coverage_;
    }

    size_t GetMinPatternInclusion() const noexcept {
        return min_pattern_inclusion_;
    }

    double GetMaxRhsDeviation() const noexcept {
        return max_rhs_deviation_;
    }

    std::vector<Highlight> const& GetHighlights() const noexcept {
        return highlights_;
    }
};

}  // namespace algos::pattern_fd
