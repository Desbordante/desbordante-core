#include "core/algorithms/rfd/rfd.h"

#include <stdexcept>
#include <string>

#include "core/model/table/column.h"
#include "core/model/table/relational_schema.h"

namespace algos::rfd {

std::string RFD::ToString() const {
    if (!schema) throw std::runtime_error("Invalid RFD (No schema)");

    std::string result = "[";
    for (std::size_t i = 0; i < lhs_indices.size(); ++i) {
        if (i != 0) result += ", ";
        result += schema->GetColumn(lhs_indices[i])->GetName();
    }
    result += "] -> [" + schema->GetColumn(rhs_index)->GetName() +
              "] (conf=" + std::to_string(confidence) + ", supp=" + std::to_string(support) + ")";
    return result;
}

}  // namespace algos::rfd
