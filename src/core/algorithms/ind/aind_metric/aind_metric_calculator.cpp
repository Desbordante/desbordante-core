#include "aind_metric_calculator.h"

namespace algos::aind_metric_calculator {
double AINDMetricCalculator::CalculateG3(size_t violating_tuple_count, size_t lhs_tuple_count) {
    if (lhs_tuple_count == 0) {
        return 1.0;
    }

    return 1.0 - static_cast<double>(violating_tuple_count) / static_cast<double>(lhs_tuple_count);
}

double AINDMetricCalculator::CalculateG3Prime(size_t violating_unique_count,
                                              size_t lhs_unique_count) {
    if (lhs_unique_count == 0) {
        return 0.0;
    }

    return static_cast<double>(violating_unique_count) / static_cast<double>(lhs_unique_count);
}

config::ErrorType AINDMetricCalculator::CalculateError(AINDMeasure metric, size_t violating_count,
                                                       size_t lhs_count) {
    switch (metric) {
        case AINDMeasure::kG3:
            return 1.0 - CalculateG3(violating_count, lhs_count);

        case AINDMeasure::kG3Prime:
            return CalculateG3Prime(violating_count, lhs_count);
    }

    return 0.0;
}

config::ErrorType AINDMetricCalculator::CalculateError(AINDMeasure measure,
                                                       size_t violating_rows_count,
                                                       size_t lhs_rows_count,
                                                       size_t violating_clusters_count,
                                                       size_t lhs_unique_count) {
    switch (measure) {
        case AINDMeasure::kG3:
            return 1.0 - CalculateG3(violating_rows_count, lhs_rows_count);

        case AINDMeasure::kG3Prime:
            return CalculateG3Prime(violating_clusters_count, lhs_unique_count);
    }

    throw std::logic_error("Unknown AIND measure");
}

}  // namespace algos::aind_metric_calculator
