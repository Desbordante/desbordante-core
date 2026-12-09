#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "core/algorithms/algorithm.h"
#include "core/algorithms/cfd/cfd_verifier/cfd_stats_calculator.h"
#include "core/config/tabular_data/input_table_type.h"

namespace algos::cfd_verifier {

using CFDAttributeValuePair = std::pair<std::string, std::string>;

// TODO: CFDVerifier accepts a single RawCFD pattern. CFUN produces a CCFD
// (embedded FD + tableau); verifying a CCFD currently requires splitting the
// tableau into RawCFDs. Decide whether to add a CCFD overload/adapter here or
// keep the split workflow documented in examples/basic/mining_cfun.py.
class CFDVerifier : public Algorithm {
private:
    config::InputTable input_table_;

    cfd::RawCFD raw_cfd_rule_;
    cfd::ItemsetCFD cfd_;

    int minsup_ = 0;
    double minconf_ = 0.0;

    std::shared_ptr<cfd::CFDRelationData> relation_;
    CFDStatsCalculator stats_calculator_;

    void VerifyCFD();

    void RegisterOptions();

    void ResetState() override {
        stats_calculator_.ResetState();
    };

    void CalculateStatistics() {
        stats_calculator_.CalculateStatistics();
    }

protected:
    void LoadDataInternal() override;
    void MakeExecuteOptsAvailable() override;
    void ExecuteInternal() override;

public:
    CFDVerifier();

    int GetRealSupport() const {
        return stats_calculator_.GetSupport();
    };

    double GetRealConfidence() const {
        return stats_calculator_.GetConfidence();
    };

    bool CFDHolds() const {
        return (stats_calculator_.GetSupport() >= minsup_) &&
               (stats_calculator_.GetConfidence() >= minconf_);
    };

    size_t GetNumRowsViolatingCFD() const {
        return stats_calculator_.GetNumRowsViolatingCFD();
    }

    std::vector<Highlight> const& GetHighlights() const {
        return stats_calculator_.GetHighlights();
    };

    size_t GetNumClustersViolatingCFD() const {
        return stats_calculator_.GetNumClustersViolatingCFD();
    }
};

}  // namespace algos::cfd_verifier
