#pragma once
#include <list>

#include "core/algorithms/cfd/cfdfinder/model/expansion/constant_expansion_strategy.h"
#include "core/algorithms/cfd/cfdfinder/types/hyfd_types.h"

namespace algos::cfdfinder {
class PositiveNegativeConstantExpansion : public ConstantExpansion {
private:
    std::list<Pattern> GetChildPatterns(Pattern const& pattern,
                                        Cluster const& cluster) const override;

public:
    explicit PositiveNegativeConstantExpansion(CFDFinderRelationData const& relation)
        : ConstantExpansion(relation) {}
};

}  // namespace algos::cfdfinder
