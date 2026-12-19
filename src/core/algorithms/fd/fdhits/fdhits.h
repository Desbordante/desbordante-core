#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/algorithms/fd/fd_algorithm.h"
#include "core/algorithms/fd/fdhits/pli_table.h"
#include "core/algorithms/fd/hycommon/types.h"
#include "core/config/custom_random_seed/type.h"
#include "core/config/fdhits_mode/type.h"
#include "core/config/tabular_data/input_table_type.h"

namespace algos::fd::fdhits {

class FDHits : public FDAlgorithm {
private:
    void MakeExecuteOptsAvailableFDInternal() final;

    void ResetStateFd() final {}

    double sampling_factor_ = 0.3;
    config::FDHitsModeType mode_ = "union";
    config::CustomRandomSeedType custom_random_opt_;

    config::InputTable input_table_;
    std::shared_ptr<RelationalSchema const> schema_;
    std::optional<PLITable> pli_table_;
    std::vector<hy::ClusterId> og_mapping_;

    void LoadDataInternal() override;
    void ExecuteInternal() override;

    void RegisterFDs(std::vector<std::pair<std::vector<size_t>, size_t>> const& fds,
                     std::vector<hy::ClusterId> const& og_mapping);

public:
    FDHits();
};

}  // namespace algos::fd::fdhits
