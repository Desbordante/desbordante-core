#include "core/algorithms/pattern_fd/verifier/pattern_fd_verifier.h"

#include <stdexcept>
#include <string>
#include <unordered_set>

#include "core/config/column_index/validate_index.h"
#include "core/config/exceptions.h"
#include "core/config/names_and_descriptions.h"
#include "core/config/option_using.h"
#include "core/config/tabular_data/input_table/option.h"
#include "core/model/table/column_encoded_relation_data.h"

namespace algos::pattern_fd {

PatternFDVerifier::PatternFDVerifier() {
    RegisterOptions();
    MakeOptionsAvailable({config::kTableOpt.GetName()});
}

void PatternFDVerifier::RegisterOptions() {
    DESBORDANTE_OPTION_USING;

    auto check_row_count = [this](char const* name) {
        return [this, name](unsigned int value) {
            auto const num_rows = relation_->GetNumRows();
            if (value == 0 || value > num_rows) {
                throw config::ConfigurationError(std::string(name) + " must be between 1 and " +
                                                 std::to_string(num_rows) + " inclusive.");
            }
        };
    };
    auto check_deviation = [](double deviation) {
        if (!(deviation >= 0.0 && deviation <= 1.0)) {
            throw config::ConfigurationError("max_rhs_deviation must be between 0 and 1.");
        }
    };

    RegisterOption(config::kTableOpt(&input_table_));
    RegisterOption(Option{&rule_, kPatternFDRule, kDPatternFDRule}.SetValueCheck(
            [this](PatternFD const& rule) { ValidateRule(rule); }));
    RegisterOption(Option{&check_capture_ambiguity_, kCheckCaptureAmbiguity,
                          kDCheckCaptureAmbiguity, false});
    RegisterOption(
            Option{&min_pattern_fd_coverage_, kMinPatternFDCoverage, kDMinPatternFDCoverage, 1u}
                    .SetValueCheck(check_row_count(kMinPatternFDCoverage)));
    RegisterOption(Option{&min_pattern_inclusion_threshold_, kMinPatternInclusion,
                          kDMinPatternInclusion, 1u}
                           .SetValueCheck(check_row_count(kMinPatternInclusion)));
    RegisterOption(Option{&max_rhs_deviation_threshold_, kMaxRhsDeviation, kDMaxRhsDeviation, 0.0}
                           .SetValueCheck(check_deviation));
}

void PatternFDVerifier::ValidateRule(PatternFD const& rule) const {
    auto const num_columns = relation_->GetNumColumns();
    std::unordered_set<config::IndexType> const lhs_columns(rule.lhs_indices.begin(),
                                                            rule.lhs_indices.end());
    if (lhs_columns.size() != rule.lhs_indices.size()) {
        throw config::ConfigurationError("Pattern FD LHS column indices must be unique.");
    }
    for (auto column : rule.lhs_indices) {
        config::ValidateIndex(column, num_columns);
    }
    if (rule.rhs_indices.empty()) {
        throw config::ConfigurationError("Pattern FD must specify at least one RHS column.");
    }
    std::unordered_set<config::IndexType> const rhs_columns(rule.rhs_indices.begin(),
                                                            rule.rhs_indices.end());
    if (rhs_columns.size() != rule.rhs_indices.size()) {
        throw config::ConfigurationError("Pattern FD RHS column indices must be unique.");
    }
    for (auto column : rule.rhs_indices) {
        config::ValidateIndex(column, num_columns);
        if (lhs_columns.contains(column)) {
            throw config::ConfigurationError("Pattern FD RHS columns must not occur in the LHS.");
        }
    }
    if (rule.tableau.empty()) {
        throw config::ConfigurationError("Pattern FD tableau must contain at least one row.");
    }

    for (size_t i = 0; i < rule.tableau.size(); ++i) {
        auto const& patterns = rule.tableau[i];
        if (patterns.lhs.size() != rule.lhs_indices.size()) {
            throw config::ConfigurationError("Pattern FD tableau row " + std::to_string(i) +
                                             " must specify a pattern for each LHS column.");
        }
        if (patterns.rhs.size() != rule.rhs_indices.size()) {
            throw config::ConfigurationError("Pattern FD tableau row " + std::to_string(i) +
                                             " must specify a pattern for each RHS column.");
        }
    }
}

void PatternFDVerifier::ValidateCaptures() const {
    auto validate = [this](size_t tableau_row, config::IndicesType const& indices,
                           std::vector<Pattern> const& patterns) {
        for (size_t i = 0; i < patterns.size(); ++i) {
            auto const& pattern = patterns[i];
            if (!pattern.IsAmbiguous()) continue;

            auto const& column = relation_->GetColumnData(indices[i]);
            for (auto const& value : column.GetUniqueValues()) {
                if (!pattern.IsAmbiguousFor(value)) continue;
                throw config::ConfigurationError(
                        "Ambiguous capture in Pattern FD tableau row " +
                        std::to_string(tableau_row) + ", column " + std::to_string(indices[i]) +
                        " for pattern '" + pattern.ToString() + "' and value '" + value + "'.");
            }
        }
    };

    for (size_t i = 0; i < rule_.tableau.size(); ++i) {
        validate(i, rule_.lhs_indices, rule_.tableau[i].lhs);
        validate(i, rule_.rhs_indices, rule_.tableau[i].rhs);
    }
}

void PatternFDVerifier::LoadDataInternal() {
    relation_ = model::ColumnEncodedRelationData::CreateFrom(
            input_table_, 0, std::make_shared<model::ValueDictionary>());

    if (relation_->GetNumRows() == 0) {
        throw std::runtime_error("Got an empty dataset: Pattern FD verifying is meaningless.");
    }
}

void PatternFDVerifier::MakeExecuteOptsAvailable() {
    using namespace config::names;
    MakeOptionsAvailable({kPatternFDRule, kCheckCaptureAmbiguity, kMinPatternFDCoverage,
                          kMinPatternInclusion, kMaxRhsDeviation});
}

void PatternFDVerifier::ExecuteInternal() {
    if (check_capture_ambiguity_) ValidateCaptures();

    stats_calculator_ = PatternFDStatsCalculator(relation_, rule_);
    stats_calculator_.CalculateStatistics();
    holds_ = GetLhsCoverage() >= min_pattern_fd_coverage_ &&
             GetMinPatternInclusion() >= min_pattern_inclusion_threshold_ &&
             GetMaxRhsDeviation() <= max_rhs_deviation_threshold_;
}

}  // namespace algos::pattern_fd
