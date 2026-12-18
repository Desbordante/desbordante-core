#pragma once

#include "core/algorithms/algorithm.h"
#include "core/algorithms/ind/aind_metric/aind_metric.h"
#include "core/config/error/type.h"
#include "core/config/indices/type.h"
#include "core/config/tabular_data/input_table_type.h"

namespace algos::aind_metric_calculator {
class AINDMetricCalculator {
public:
    // Duplicate-unaware metric (G3').
    static double CalculateG3Prime(size_t violating_unique_count, size_t lhs_unique_count);

    // Duplicate-aware metric (G3).
    static double CalculateG3(size_t violating_tuple_count, size_t lhs_tuple_count);

    static config::ErrorType CalculateError(AINDMeasure metric, size_t violating_count,
                                            size_t lhs_count);

    static config::ErrorType CalculateError(AINDMeasure measure, size_t violating_rows_count,
                                            size_t lhs_rows_count, size_t violating_clusters_count,
                                            size_t lhs_unique_count);
};

}  // namespace algos::aind_metric_calculator
