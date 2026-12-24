#include "core/algorithms/pattern_fd/verifier/pattern_fd_stats_calculator.h"

#include <algorithm>
#include <utility>

namespace algos::pattern_fd {

std::optional<PatternFDStatsCalculator::CaptureTuple> PatternFDStatsCalculator::MatchTuple(
        config::IndicesType const& indices, std::vector<Pattern> const& patterns,
        model::TupleIndex row) const {
    CaptureTuple key;
    key.reserve(patterns.size());
    for (size_t i = 0; i < patterns.size(); ++i) {
        auto const& column = relation_->GetColumnData(indices[i]);
        auto fragment = patterns[i].Apply(column.GetStringValue(row));
        if (!fragment) return std::nullopt;
        key.push_back(*fragment);
    }
    return key;
}

PatternFDStatsCalculator::Clusters PatternFDStatsCalculator::BuildLhsClusters(
        size_t tableau_row, std::vector<bool>& covered_rows) const {
    Clusters clusters;
    for (model::TupleIndex row = 0; row < relation_->GetNumRows(); ++row) {
        if (auto key = MatchTuple(rule_.lhs_indices, rule_.tableau[tableau_row].lhs, row)) {
            clusters[std::move(*key)].push_back(row);
            covered_rows[row] = true;
        }
    }
    return clusters;
}

size_t PatternFDStatsCalculator::CheckRhs(size_t tableau_row, Cluster cluster,
                                          std::vector<Highlight>& highlights) const {
    auto const& patterns = rule_.tableau[tableau_row].rhs;
    Clusters rhs_groups;
    Cluster unmatched_rows;
    size_t largest_group_size = 0;
    size_t num_largest_groups = 0;
    for (auto row : cluster) {
        auto key = MatchTuple(rule_.rhs_indices, patterns, row);
        if (!key) {
            unmatched_rows.push_back(row);
            continue;
        }

        auto& group = rhs_groups[std::move(*key)];
        group.push_back(row);
        if (group.size() > largest_group_size) {
            largest_group_size = group.size();
            num_largest_groups = 1;
        } else if (group.size() == largest_group_size) {
            ++num_largest_groups;
        }
    }

    size_t const deviations = cluster.size() - largest_group_size;
    if (deviations == 0) return 0;

    std::vector<Cluster> violating_groups;
    violating_groups.reserve(rhs_groups.size() - (num_largest_groups == 1 ? 1 : 0));
    for (auto& [_, group] : rhs_groups) {
        if (num_largest_groups == 1 && group.size() == largest_group_size) continue;
        violating_groups.push_back(std::move(group));
    }
    highlights.emplace_back(tableau_row, std::move(cluster), std::move(unmatched_rows),
                            std::move(violating_groups));
    return deviations;
}

void PatternFDStatsCalculator::CalculateStatistics() {
    std::vector<bool> covered_rows(relation_->GetNumRows());
    std::vector<Highlight> highlights;
    size_t min_pattern_inclusion = relation_->GetNumRows();
    double max_rhs_deviation = 0.0;

    for (size_t i = 0; i < rule_.tableau.size(); ++i) {
        auto clusters = BuildLhsClusters(i, covered_rows);
        size_t lhs_matches = 0;
        size_t rhs_deviations = 0;
        for (auto& [_, cluster] : clusters) {
            lhs_matches += cluster.size();
            rhs_deviations += CheckRhs(i, std::move(cluster), highlights);
        }
        min_pattern_inclusion = std::min(min_pattern_inclusion, lhs_matches);
        if (lhs_matches == 0) continue;

        double const rhs_deviation = static_cast<double>(rhs_deviations) / lhs_matches;
        max_rhs_deviation = std::max(max_rhs_deviation, rhs_deviation);
    }

    lhs_coverage_ = std::ranges::count(covered_rows, true);
    min_pattern_inclusion_ = min_pattern_inclusion;
    max_rhs_deviation_ = max_rhs_deviation;
    highlights_ = std::move(highlights);
}

}  // namespace algos::pattern_fd
