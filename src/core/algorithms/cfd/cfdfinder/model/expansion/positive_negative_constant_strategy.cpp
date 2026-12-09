#include "core/algorithms/cfd/cfdfinder/model/expansion/positive_negative_constant_strategy.h"

#include <cstddef>
#include <utility>
#include <vector>

#include "core/algorithms/cfd/cfdfinder/model/pattern/constant_entry.h"
#include "core/algorithms/cfd/cfdfinder/model/pattern/negative_constant_entry.h"

namespace algos::cfdfinder {

void PositiveNegativeConstantExpansion::Expand(
        Pattern&& parent_pattern, Frontier& frontier, Row const& inverted_pli_rhs,
        std::shared_ptr<PruningStrategy> pruning_strategy) const {
    auto entries = parent_pattern.GetEntries();
    auto const create_constant = [](int value) { return std::make_shared<ConstantEntry>(value); };
    auto const create_negative = [](int value) {
        return std::make_shared<NegativeConstantEntry>(value);
    };
    for (size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].entry->IsConstantType()) {
            continue;
        }
        ExpandConstants(entries, i, parent_pattern, frontier, inverted_pli_rhs,
                        SupportMode::kDirect, create_constant, pruning_strategy);
        ExpandConstants(entries, i, parent_pattern, frontier, inverted_pli_rhs,
                        SupportMode::kComplement, create_negative, pruning_strategy);
    }
}

}  // namespace algos::cfdfinder
