#pragma once

#include <cstddef>
#include <memory>

#include "core/algorithms/algorithm.h"
#include "core/algorithms/fd/afd_metric/afd_metric.h"
#include "core/config/equal_nulls/type.h"
#include "core/config/error/type.h"
#include "core/config/indices/type.h"
#include "core/config/tabular_data/input_table_type.h"
#include "core/model/table/column_layout_relation_data.h"
#include "core/model/table/position_list_index.h"

namespace algos::afd_metric_calculator {

class AFDMetricCalculator : public Algorithm {
private:
    config::InputTable input_table_;

    AfdMeasure metric_;
    config::IndicesType lhs_indices_;
    config::IndicesType rhs_indices_;

    std::shared_ptr<ColumnLayoutRelationData> relation_;

    long double result_ = 0.L;

    void RegisterOptions();

    void ResetState() final {
        result_ = 0.L;
    }

protected:
    void LoadDataInternal() override;
    void MakeExecuteOptsAvailable() override;
    void ExecuteInternal() override;

public:
    // Returns the selected error (1 - AFD measure).
    // G1, G1', and Rho reuse joint_pli when supplied, or build it when needed.
    static long double CalculateError(AfdMeasure measure, model::PLI const* lhs_pli,
                                      model::PLI const* rhs_pli,
                                      ColumnLayoutRelationData const& relation,
                                      model::PLI const* joint_pli = nullptr);

    static long double CalculatePdepSelf(model::PLI const* x_pli);

    // Computes Pdep(X, X∪A) directly from X clusters and A's probing table.
    static long double CalculatePdepMeasure(model::PLI const* x_pli, model::PLI const* a_pli);

    static long double CalculateG2Error(model::PLI const* lhs_pli, model::PLI const* rhs_pli,
                                        size_t num_rows);

    static long double CalculateG3(model::PLI const* lhs_pli, model::PLI const* rhs_pli,
                                   std::size_t num_rows);

    static long double CalculateG3PrimeError(model::PLI const* lhs_pli, model::PLI const* rhs_pli,
                                             std::size_t num_rows);

    static long double CalculateTau(model::PLI const* lhs_pli, model::PLI const* rhs_pli);

    static long double CalculateMuPlus(model::PLI const* lhs_pli, model::PLI const* rhs_pli);

    static long double CalculateFI(model::PLI const* lhs_pli, model::PLI const* rhs_pli,
                                   size_t num_rows);

    static long double CalculateG1SMeasure(model::PLI const* lhs_pli, model::PLI const* rhs_pli,
                                           std::size_t num_rows);

    static long double CalculateRfiPlusMeasure(model::PLI const* lhs_pli,
                                               model::PLI const* rhs_pli);

    static long double CalculateRfiPrimePlusMeasure(model::PLI const* lhs_pli,
                                                    model::PLI const* rhs_pli);

    static long double CalculateSfiMeasure(model::PLI const* lhs_pli, model::PLI const* rhs_pli);

    static config::ErrorType CalculateZeroAryG1(ColumnData const* rhs,
                                                unsigned long long num_tuple_pairs);

    static config::ErrorType CalculateG1Error(model::PLI const* lhs_pli,
                                              model::PLI const* joint_pli,
                                              unsigned long long num_tuple_pairs);

    static config::ErrorType CalculateG1PrimeError(model::PLI const* lhs_pli,
                                                   model::PLI const* joint_pli,
                                                   unsigned long long normalization);

    // Builds a PLI over all columns to exclude identical full-row pairs from
    // the normalization. Pass a precomputed normalization to the other overload
    // to avoid rebuilding this PLI on each call.
    static config::ErrorType CalculateG1PrimeError(model::PLI const* lhs_pli,
                                                   model::PLI const* joint_pli,
                                                   ColumnLayoutRelationData const& relation);

    static config::ErrorType CalculateZeroAryG1Prime(ColumnData const* rhs,
                                                     ColumnLayoutRelationData const& relation);

    static config::ErrorType CalculateZeroAryG1Prime(ColumnData const* rhs,
                                                     unsigned long long num_tuple_pairs,
                                                     unsigned long long normalization);

    static config::ErrorType CalculateRhoMeasure(model::PLI const* x_pli, model::PLI const* xa_pli);

    long double GetResult() const {
        return result_;
    }

    AFDMetricCalculator();
};

}  // namespace algos::afd_metric_calculator
