#include "core/algorithms/dc/measures/measure.h"

#include <algorithm>
#include <functional>
#include <numeric>
#include <ranges>
#include <unordered_set>
#include <vector>

#include "core/algorithms/dc/dc_verifier/dc_verifier.h"
#include "core/util/get_preallocated_vector.h"

namespace algos::dc {

double Measure::G1() const {
    double viol_size = static_cast<double>(verifier_.GetViolations().size());
    return 1 - viol_size / (rel_size_ * rel_size_);
}

double Measure::G1Norm() const {
    std::vector<size_t> freqs = GetFrequencies();
    auto square = [](size_t x) { return x * x; };
    auto squares = freqs | std::views::transform(square);
    size_t sum = std::accumulate(squares.begin(), squares.end(), 0ul);
    double viol_size = static_cast<double>(verifier_.GetViolations().size());
    double denom = static_cast<double>(rel_size_ * rel_size_ - sum);

    if (denom == 0) return 1.0;

    return 1 - viol_size / denom;
}

double Measure::G2() const {
    // Collect all rows that participate in a violating pair
    std::unordered_set<size_t> participating_rows;
    for (auto const [i, j] : verifier_.GetViolations()) {
        participating_rows.insert({i, j});
    }

    return 1 - static_cast<double>(participating_rows.size()) / rel_size_;
}

std::vector<size_t> Measure::GetFrequencies() const {
    auto freqs = verifier_.GetFrequencies();
    std::vector<size_t> res = util::GetPreallocatedVector<size_t>(freqs.size());
    auto get_count = [](auto const& item) { return item.second; };
    std::transform(freqs.begin(), freqs.end(), std::back_inserter(res), get_count);
    return res;
}

Measure::Measure(algos::DCVerifier const& verifier)
    : rel_size_(verifier.relation_->GetNumRows()), verifier_(verifier) {}

double Measure::Get(MeasureType type) {
    switch (type) {
        case MeasureType::kG1:
            return G1();
        case MeasureType::kG1Norm:
            return G1Norm();
        case MeasureType::kG2:
            return G2();
    }

    throw std::invalid_argument("Current measure is not supported");
}

}  // namespace algos::dc
