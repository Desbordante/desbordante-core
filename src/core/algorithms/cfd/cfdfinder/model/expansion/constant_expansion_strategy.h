#pragma once

#include <list>

#include "core/algorithms/cfd/cfdfinder/model/cfdfinder_relation_data.h"
#include "core/algorithms/cfd/cfdfinder/model/expansion/expansion_strategy.h"
#include "core/algorithms/cfd/cfdfinder/types/hyfd_types.h"

namespace algos::cfdfinder {

class ConstantExpansion : public ExpansionStrategy {
protected:
    CFDFinderRelationData const& relation_;

    virtual std::list<Pattern> GetChildPatterns(Pattern const& pattern,
                                                Cluster const& cluster) const;

public:
    explicit ConstantExpansion(CFDFinderRelationData const& relation) : relation_(relation) {}

    Pattern GenerateNullPattern(BitSet const& attributes) const override;
    std::list<Pattern> GetChildPatterns(Pattern const& current_pattern) const override;
};

}  // namespace algos::cfdfinder
