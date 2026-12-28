#pragma once

#include <functional>
#include <memory>
#include <numeric>
#include <unordered_map>
#include <vector>

#include "core/algorithms/dc/measures/enums.h"

namespace algos {
class DCVerifier;
}

namespace algos::dc {

class Measure {
private:
    size_t rel_size_;
    algos::DCVerifier const& verifier_;

    double G1() const;

    double G1Norm() const;

    double G2() const;

    std::vector<size_t> GetFrequencies() const;

public:
    explicit Measure(algos::DCVerifier const& verifier);

    // Get a certain measure by its type
    double Get(MeasureType type);
};

}  // namespace algos::dc
