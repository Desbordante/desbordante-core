#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <memory>
#include <vector>

#include "core/algorithms/cfd/cfdfinder/types/cluster_maps.h"
#include "core/model/table/column_data.h"
#include "core/model/table/idataset_stream.h"
#include "core/model/table/relation_data.h"
#include "core/model/table/relational_schema.h"

namespace algos::cfdfinder {

class CFDFinderRelationData final : public RelationData {
private:
    ClusterMaps cluster_maps_;
    std::vector<std::vector<int>> singleton_rows_;

public:
    CFDFinderRelationData(std::unique_ptr<RelationalSchema> schema,
                          std::vector<ColumnData> column_data, ClusterMaps cluster_maps);

    [[nodiscard]] size_t GetNumRows() const final {
        if (column_data_.empty()) {
            return 0;
        }
        return column_data_[0].GetProbingTable().size();
    }

    ClusterMaps const& GetClusterMaps() const {
        return cluster_maps_;
    }

    size_t GetClusterId(size_t column_index, int row_index) const {
        auto const& column = column_data_[column_index];
        auto value = column.GetProbingTableValue(row_index);
        if (!ColumnData::IsValueSingleton(value)) {
            return value - 1;
        }

        auto num_non_singleton = column.GetPositionListIndex()->GetNumNonSingletonCluster();
        if (num_non_singleton == 0) {
            return row_index;
        }

        auto const& singletons = singleton_rows_[column_index];
        auto it = std::lower_bound(singletons.begin(), singletons.end(), row_index);
        assert(it != singletons.end() && *it == row_index);
        return num_non_singleton + (it - singletons.begin());
    }

    size_t GetNumClusters(size_t column_index) const {
        auto const& column = column_data_[column_index];
        auto num_non_singleton = column.GetPositionListIndex()->GetNumNonSingletonCluster();
        return num_non_singleton == 0 ? column.GetProbingTable().size()
                                      : num_non_singleton + singleton_rows_[column_index].size();
    }

    static std::unique_ptr<CFDFinderRelationData> CreateFrom(model::IDatasetStream& data_stream,
                                                             bool is_null_eq_null);
};
}  // namespace algos::cfdfinder
