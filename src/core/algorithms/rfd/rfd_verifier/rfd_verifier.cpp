#include "rfd_verifier.h"

#include <algorithm>
#include <ranges>
#include <string>

#include "core/algorithms/rfd/distance_metric.h"
#include "core/config/descriptions.h"
#include "core/config/exceptions.h"
#include "core/config/names.h"
#include "core/config/option_using.h"
#include "core/config/tabular_data/input_table/option.h"

namespace algos::rfd {

RFDVerifier::RFDVerifier() {
    RegisterOptions();
    MakeOptionsAvailable({config::kTableOpt.GetName()});
}

void RFDVerifier::RegisterOptions() {
    DESBORDANTE_OPTION_USING;

    auto get_num_columns = [this]() { return num_attributes_; };

    auto check_rfd = [this](RFD const& rfd) {
        if (rfd.lhs_indices.empty()) {
            throw config::ConfigurationError("RFD LHS must not be empty");
        }

        for (std::size_t lhs_index : rfd.lhs_indices) {
            if (lhs_index >= num_attributes_) {
                throw config::ConfigurationError("LHS index out of range");
            }
        }

        if (rfd.rhs_index >= num_attributes_) {
            throw config::ConfigurationError("RHS index out of range");
        }

        if (std::ranges::find(rfd.lhs_indices, rfd.rhs_index) != rfd.lhs_indices.end()) {
            throw config::ConfigurationError("RFD RHS column cannot also be in LHS");
        }

        std::vector<std::size_t> sorted_indices = rfd.lhs_indices;

        std::ranges::sort(sorted_indices);

        if (std::ranges::adjacent_find(sorted_indices) != sorted_indices.end()) {
            throw config::ConfigurationError("RFD LHS contains duplicate column indices");
        }
    };

    auto default_min_similarity = [get_num_columns]() {
        return std::vector<double>(get_num_columns(), 1.0);
    };

    auto normalize_min_similarity = [get_num_columns](std::vector<double>& similarities) {
        if (similarities.size() == 1) {
            double const value = similarities.front();

            similarities.assign(get_num_columns(), value);
        }
    };

    auto check_min_similarity = [get_num_columns](std::vector<double> const& similarities) {
        if (similarities.size() != get_num_columns()) {
            throw config::ConfigurationError(
                    "min_similarity size must match "
                    "the number of table columns");
        }

        bool const values_are_valid = std::ranges::all_of(
                similarities, [](double value) { return value >= 0.0 && value <= 1.0; });

        if (!values_are_valid) {
            throw config::ConfigurationError("min_similarity values must be in [0, 1]");
        }
    };

    auto check_min_confidence = [](double value) {
        if (!(0.0 <= value && value <= 1.0)) {
            throw config::ConfigurationError("minconf must be in [0, 1], got " +
                                             std::to_string(value));
        }
    };

    auto default_metrics = [get_num_columns]() {
        return config::CustomMetricsOptionType(get_num_columns(), EqualityMetric());
    };

    auto normalize_metrics = [](config::CustomMetricsOptionType& metrics) {
        for (auto& metric : metrics) {
            if (metric == nullptr) {
                metric = EqualityMetric();
            }
        }
    };

    auto check_metrics = [get_num_columns](config::CustomMetricsOptionType const& metrics) {
        if (metrics.size() != get_num_columns()) {
            throw config::ConfigurationError(
                    "metrics size must match "
                    "the number of table columns");
        }
    };

    RegisterOption(config::kTableOpt(&input_table_));
    RegisterOption(Option<RFD>{&rfd_, kRfd, kDRfd}.SetValueCheck(check_rfd));
    RegisterOption(Option<config::CustomMetricsOptionType>{
            &metrics_, kCustomMetrics, kDCustomMetrics,
            Option<config::CustomMetricsOptionType>::DefaultFunc(default_metrics)}
                           .SetNormalizeFunc(normalize_metrics)
                           .SetValueCheck(check_metrics));
    RegisterOption(Option<std::vector<double>>{
            &min_similarity_, kRfdMinSimilarity, kDRfdMinSimilarity,
            Option<std::vector<double>>::DefaultFunc(default_min_similarity)}
                           .SetNormalizeFunc(normalize_min_similarity)
                           .SetValueCheck(check_min_similarity));
    RegisterOption(
            Option{&min_confidence_, kMinimumConfidence, kDMinimumConfidence, 1.0}.SetValueCheck(
                    check_min_confidence));
}

void RFDVerifier::BuildTypedMetrics() {
    auto const& column_data = typed_relation_->GetColumnData();
    typed_metrics_.clear();
    typed_metrics_.reserve(num_attributes_);
    for (std::size_t attribute = 0; attribute < num_attributes_; ++attribute) {
        auto const& column = column_data[attribute];
        typed_metrics_.push_back(metrics_[attribute]->SetType(
                &column.GetType(), input_table_->GetColumnName(attribute)));
    }
}

bool RFDVerifier::ValuesMatch(std::size_t attribute, std::size_t first_row,
                              std::size_t second_row) const {
    auto const& column = typed_relation_->GetColumnData()[attribute];

    if (column.IsNullOrEmpty(first_row) || column.IsNullOrEmpty(second_row)) {
        return false;
    }

    std::byte const* first_value = column.GetValue(first_row);
    std::byte const* second_value = column.GetValue(second_row);

    double const distance = (*typed_metrics_[attribute])(first_value, second_value);

    double const max_distance = 1.0 - min_similarity_[attribute];

    return distance <= max_distance;
}

void RFDVerifier::ExecuteInternal() {
    BuildTypedMetrics();

    std::size_t lhs_pairs = 0;
    std::size_t both_pairs = 0;

    for (std::size_t first_row = 0; first_row < num_rows_; ++first_row) {
        for (std::size_t second_row = first_row + 1; second_row < num_rows_; ++second_row) {
            bool lhs_matches = true;
            for (std::size_t attribute : rfd_.lhs_indices) {
                if (!ValuesMatch(attribute, first_row, second_row)) {
                    lhs_matches = false;
                    break;
                }
            }

            if (!lhs_matches) {
                continue;
            }

            ++lhs_pairs;

            if (ValuesMatch(rfd_.rhs_index, first_row, second_row)) {
                ++both_pairs;
            } else {
                violations_.emplace_back(first_row, second_row);
            }
        }
    }

    support_ = static_cast<double>(lhs_pairs) / total_pairs_;

    confidence_ = lhs_pairs == 0 ? 0.0 : static_cast<double>(both_pairs) / lhs_pairs;

    holds_ = confidence_ >= min_confidence_;
}

void RFDVerifier::MakeExecuteOptsAvailable() {
    using namespace config::names;

    MakeOptionsAvailable({kRfd, kCustomMetrics, kRfdMinSimilarity, kMinimumConfidence});
}

void RFDVerifier::LoadDataInternal() {
    typed_relation_ = model::ColumnLayoutTypedRelationData::CreateFrom(*input_table_, true);
    input_table_->Reset();
    num_rows_ = typed_relation_->GetNumRows();
    num_attributes_ = typed_relation_->GetNumColumns();

    if (num_rows_ < 2) {
        throw config::ConfigurationError("RFD verifier requires at least 2 rows");
    }

    if (num_attributes_ < 2) {
        throw config::ConfigurationError("RFD verifier requires at least 2 columns");
    }

    total_pairs_ = (num_rows_ * (num_rows_ - 1)) / 2;
}

void RFDVerifier::ResetState() {
    holds_ = false;
    support_ = 0.0;
    confidence_ = 0.0;
    violations_.clear();
}

}  // namespace algos::rfd
