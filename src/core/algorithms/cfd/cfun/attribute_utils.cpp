#include "core/algorithms/cfd/cfun/attribute_utils.h"

#include <vector>

#include "core/algorithms/cfd/cfun/quadruple.h"
#include "core/util/bitset_utils.h"

namespace algos::cfd::cfun {
AttributeIndex::AttributeIndex(std::vector<Quadruple> const& level) {
    index_.reserve(level.size());
    for (auto const& candidate : level) {
        index_.emplace(candidate.GetAttributes(), &candidate);
    }
}

std::vector<Quadruple const*> AttributeIndex::GetImmediateSubsets(
        Quadruple::AttributeSet const& attributes) const {
    std::vector<Quadruple const*> subsets;
    subsets.reserve(attributes.count());

    auto subset = attributes;

    util::ForEachIndex(attributes, [&](auto attr) {
        subset.reset(attr);

        if (auto it = index_.find(subset); it != index_.end()) {
            subsets.push_back(it->second);
        }
        subset.set(attr);
    });

    return subsets;
}
}  // namespace algos::cfd::cfun
