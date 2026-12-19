#include "core/algorithms/fd/fdhits/fdhits.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

#include <boost/dynamic_bitset.hpp>

#include "core/algorithms/fd/fdhits/edgecollectors/edge_hash_collector.h"
#include "core/algorithms/fd/fdhits/edgecollectors/vec_edge_collector.h"
#include "core/algorithms/fd/fdhits/edges/default_edge.h"
#include "core/algorithms/fd/fdhits/edges/multi_fd.h"
#include "core/algorithms/fd/fdhits/pli_table.h"
#include "core/algorithms/fd/fdhits/problems/fd_problem.h"
#include "core/algorithms/fd/fdhits/problems/multi_fd_problem.h"
#include "core/algorithms/fd/fdhits/sampling/fd_sampler.h"
#include "core/algorithms/fd/fdhits/treesearch/treesearch_de.h"
#include "core/algorithms/fd/fdhits/treesearch/treesearch_multi.h"
#include "core/algorithms/fd/fdhits/validator/pli_validator.h"
#include "core/algorithms/fd/hycommon/preprocessor.h"
#include "core/config/custom_random_seed/option.h"
#include "core/config/fdhits_mode/option.h"
#include "core/config/names.h"
#include "core/config/tabular_data/input_table/option.h"
#include "core/model/table/create_stripped_partitions.h"
#include "core/util/logger.h"

namespace algos::fd::fdhits {

FDHits::FDHits() {
    RegisterOption(config::kTableOpt(&input_table_));
    MakeOptionsAvailable({config::names::kTable});
    RegisterOption(config::kFDHitsModeOpt(&mode_));
    RegisterOption(config::kCustomRandomFlagOpt(&custom_random_opt_));
}

void FDHits::MakeExecuteOptsAvailableFDInternal() {
    MakeOptionsAvailable({config::names::kFDHitsMode, config::kCustomRandomFlagOpt.GetName()});
}

void FDHits::RegisterFDs(std::vector<std::pair<std::vector<size_t>, size_t>> const& fds,
                         std::vector<hy::ClusterId> const& og_mapping) {
    auto const* schema = schema_.get();
    for (auto const& [lhs_indices, rhs_index] : fds) {
        boost::dynamic_bitset<> mapped_lhs(schema->GetNumColumns());
        for (size_t idx : lhs_indices) {
            auto mapped = og_mapping[idx];
            mapped_lhs.set(mapped);
        }
        Vertical lhs_v(schema, std::move(mapped_lhs));

        auto const mapped_rhs = og_mapping[rhs_index];
        Column rhs_c(schema, schema->GetColumn(mapped_rhs)->GetName(), mapped_rhs);

        RegisterFd(std::move(lhs_v), std::move(rhs_c), schema_);
    }
}

void FDHits::LoadDataInternal() {
    schema_ = RelationalSchema::CreateFrom(*input_table_);
    auto plis = model::CreateStrippedPartitions(*input_table_);
    if (plis.empty()) {
        throw std::runtime_error("Got an empty dataset: FD mining is meaningless.");
    }
    og_mapping_ = hy::util::SortAndGetMapping(plis);
    auto inverse = hy::util::BuildInvertedPlis(plis);
    pli_table_.emplace(std::move(plis), std::move(inverse), schema_->GetName());
}

void FDHits::ExecuteInternal() {
    auto const& pli_table = pli_table_.value();
    size_t const column_count = pli_table.GetColumnCount();
    LOG_DEBUG("FDHits started: mode={}, columns={}", mode_, column_count);

    std::vector<std::pair<std::vector<size_t>, size_t>> raw_fds;

    if (mode_ == "per_target") {
        EdgeHashCollector<edges::DefaultEdge> known_edges;

        struct TargetFDCollector {
            size_t target{};
            std::vector<std::pair<std::vector<size_t>, size_t>>& sink;

            void Consume(edges::DefaultEdge const& lhs) {
                sink.emplace_back(lhs.GetNodes(), target);
            }
        };

        for (size_t target = 0; target < pli_table.GetColumnCount(); ++target) {
            using Problem = problems::FDProblem;
            using EdgeType = edges::DefaultEdge;

            Problem problem(target, pli_table);
            Sampler<Problem> sampling(problem, sampling_factor_, custom_random_opt_);

            EdgeHashCollector<EdgeType> collector;
            // A row pair is a counterexample for every RHS in its difference set.
            for (auto const& edge : known_edges.Edges()) {
                if (edge.Contains(target)) collector.Consume(edge);
            }
            for (size_t c = 0; c < pli_table.GetColumnCount(); ++c) {
                if (c != target) {
                    sampling.SamplePLI(pli_table.GetColumnPli(c), collector);
                }
            }

            Hypergraph<EdgeType> input = collector.ToGraph(pli_table.GetColumnCount());

            TargetFDCollector consumer{target, raw_fds};

            PLIValidator<EdgeType, TargetFDCollector, Sampler<Problem>, Problem> validator(
                    pli_table, consumer, problem, sampling);

            SearchDE(input, validator, target);
            for (auto& edge : input) {
                known_edges.Consume(std::move(edge));
            }
        }
    } else {
        using Problem = problems::MultiFDProblem;
        using EdgeType = Problem::EdgeType;
        Problem problem(pli_table);

        Sampler<Problem> sampling(problem, sampling_factor_, custom_random_opt_);

        EdgeHashCollector<EdgeType> collector;
        for (size_t c = 0; c < pli_table.GetColumnCount(); ++c) {
            sampling.SamplePLI(pli_table.GetColumnPli(c), collector);
        }

        Hypergraph<EdgeType> input = collector.ToGraph(pli_table.GetColumnCount() * 2);

        VecEdgeCollector<EdgeType> results_collector;

        PLIValidator<EdgeType, VecEdgeCollector<EdgeType>, Sampler<Problem>, Problem> validator(
                pli_table, results_collector, problem, sampling);

        SearchMulti(input, validator);

        for (auto const& fd : results_collector) {
            auto lhs_nodes = fd.GetLhs().GetNodes();
            auto rhs_nodes = fd.GetRhs().Nodes();
            for (size_t rhs : rhs_nodes) {
                raw_fds.emplace_back(lhs_nodes, rhs);
            }
        }
    }

    std::sort(raw_fds.begin(), raw_fds.end(), [](auto const& a, auto const& b) {
        if (a.second != b.second) return a.second < b.second;
        return a.first < b.first;
    });
    raw_fds.erase(std::unique(raw_fds.begin(), raw_fds.end()), raw_fds.end());

    RegisterFDs(raw_fds, og_mapping_);
}

}  // namespace algos::fd::fdhits
