#pragma once

#include <memory>
#include <vector>

#include "core/algorithms/algorithm.h"
#include "core/algorithms/pattern_fd/verifier/pattern_fd_stats_calculator.h"
#include "core/config/tabular_data/input_table_type.h"

namespace algos::pattern_fd {

class PatternFDVerifier : public Algorithm {
private:
    config::InputTable input_table_;
    PatternFD rule_;
    bool check_capture_ambiguity_ = false;
    unsigned int min_pattern_fd_coverage_ = 1;
    unsigned int min_pattern_inclusion_threshold_ = 1;
    double max_rhs_deviation_threshold_ = 0.0;

    std::shared_ptr<model::ColumnEncodedRelationData const> relation_;
    PatternFDStatsCalculator stats_calculator_;
    bool holds_ = false;

    void RegisterOptions();
    void ValidateRule(PatternFD const& rule) const;
    void ValidateCaptures() const;

    void ResetState() noexcept override {
        stats_calculator_.ResetState();
        holds_ = false;
    }

protected:
    void LoadDataInternal() override;
    void MakeExecuteOptsAvailable() override;
    void ExecuteInternal() override;

public:
    PatternFDVerifier();

    bool Holds() const noexcept {
        return holds_;
    }

    size_t GetLhsCoverage() const noexcept {
        return stats_calculator_.GetLhsCoverage();
    }

    size_t GetMinPatternInclusion() const noexcept {
        return stats_calculator_.GetMinPatternInclusion();
    }

    double GetMaxRhsDeviation() const noexcept {
        return stats_calculator_.GetMaxRhsDeviation();
    }

    std::vector<Highlight> const& GetHighlights() const noexcept {
        return stats_calculator_.GetHighlights();
    }
};

}  // namespace algos::pattern_fd
