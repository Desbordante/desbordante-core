#pragma once

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

#include "core/algorithms/algorithm.h"
#include "core/algorithms/rfd/rfd.h"
#include "core/config/custom_metric/custom_metrics/type.h"
#include "core/config/tabular_data/input_table_type.h"
#include "core/model/table/column_layout_typed_relation_data.h"

namespace algos::rfd {

class RFDVerifier final : public Algorithm {
public:
    using RowPair = std::pair<std::size_t, std::size_t>;

private:
    config::InputTable input_table_;

    RFD rfd_;
    config::CustomMetricsOptionType metrics_;
    config::CustomMetricsType typed_metrics_;
    std::vector<double> min_similarity_;
    double min_confidence_ = 1.0;

    std::unique_ptr<model::ColumnLayoutTypedRelationData> typed_relation_;

    std::size_t num_rows_ = 0;
    std::size_t num_attributes_ = 0;
    std::size_t total_pairs_ = 0;

    bool holds_ = false;
    double support_ = 0.0;
    double confidence_ = 0.0;
    std::vector<RowPair> violations_;

    void RegisterOptions();

    void MakeExecuteOptsAvailable() override;
    void LoadDataInternal() override;
    void ExecuteInternal() override;
    void ResetState() override;

    void BuildTypedMetrics();
    bool ValuesMatch(std::size_t attribute, std::size_t first_row, std::size_t second_row) const;

public:
    RFDVerifier();

    [[nodiscard]] bool Holds() const noexcept {
        return holds_;
    }

    [[nodiscard]] double GetSupport() const noexcept {
        return support_;
    }

    [[nodiscard]] double GetConfidence() const noexcept {
        return confidence_;
    }

    [[nodiscard]] std::vector<RowPair> const& GetViolations() const noexcept {
        return violations_;
    }
};

}  // namespace algos::rfd
