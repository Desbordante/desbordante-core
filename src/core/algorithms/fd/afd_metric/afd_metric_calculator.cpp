#include "afd_metric_calculator.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>
#include <map>
#include <numeric>
#include <stdexcept>
#include <unordered_map>

#include "core/config/descriptions.h"
#include "core/config/equal_nulls/option.h"
#include "core/config/error/type.h"
#include "core/config/indices/option.h"
#include "core/config/names.h"
#include "core/config/option_using.h"
#include "core/config/tabular_data/input_table/option.h"

// AFD measure definitions and exact-FD conventions follow the comparative study:
// https://arxiv.org/abs/2312.06296

namespace algos::afd_metric_calculator {

using Cluster = model::PositionListIndex::Cluster;

namespace {

using ClusterSizeCounts = std::map<std::size_t, std::size_t>;

// Matches the experimental setting in the comparative study linked above.
constexpr long double kSfiAlpha = 0.5L;

ClusterSizeCounts GetClusterSizeCounts(model::PLI const* pli) {
    ClusterSizeCounts size_counts;
    for (Cluster const& cluster : pli->GetIndex()) {
        ++size_counts[cluster.size()];
    }

    std::size_t const singleton_count = pli->GetRelationSize() - pli->GetSize();
    if (singleton_count != 0) size_counts[1] = singleton_count;
    return size_counts;
}

long double ExpectedMutualInformationCell(std::size_t num_rows, std::size_t lhs_size,
                                          std::size_t rhs_size) {
    // Minimum possible cluster intersection: max(0, lhs_size + rhs_size - num_rows).
    // Subtract in stages to avoid unsigned overflow and underflow.
    std::size_t const rows_outside_rhs = num_rows - rhs_size;
    std::size_t const min_intersection =
            lhs_size > rows_outside_rhs ? lhs_size - rows_outside_rhs : 0;
    std::size_t const max_intersection = std::min(lhs_size, rhs_size);
    std::size_t mode = static_cast<std::size_t>((static_cast<long double>(lhs_size) + 1) *
                                                (static_cast<long double>(rhs_size) + 1) /
                                                (static_cast<long double>(num_rows) + 2));
    mode = std::clamp(mode, min_intersection, max_intersection);

    auto lower_weight = [=](long double weight, std::size_t intersection) {
        return weight * intersection * (num_rows - rhs_size - lhs_size + intersection) /
               ((rhs_size - intersection + 1.L) * (lhs_size - intersection + 1.L));
    };
    auto upper_weight = [=](long double weight, std::size_t intersection) {
        return weight * (rhs_size - intersection) * (lhs_size - intersection) /
               ((intersection + 1.L) * (num_rows - rhs_size - lhs_size + intersection + 1.L));
    };
    auto mutual_information_term = [=](std::size_t intersection) {
        if (intersection == 0) return 0.L;
        long double const count = intersection;
        return count / num_rows *
               std::log(count * num_rows / (static_cast<long double>(lhs_size) * rhs_size));
    };

    // Set the most likely intersection's relative weight to 1 and work outward
    // to reduce underflow. Divide by the total weight to normalize the result.
    long double total_weight = 1.L;
    long double weighted_term = mutual_information_term(mode);
    long double weight = 1.L;
    for (std::size_t intersection = mode; intersection > min_intersection; --intersection) {
        weight = lower_weight(weight, intersection);
        total_weight += weight;
        weighted_term += weight * mutual_information_term(intersection - 1);
    }

    weight = 1.L;
    for (std::size_t intersection = mode; intersection < max_intersection; ++intersection) {
        weight = upper_weight(weight, intersection);
        total_weight += weight;
        weighted_term += weight * mutual_information_term(intersection + 1);
    }
    return weighted_term / total_weight;
}

long double CalculateExpectedMutualInformation(model::PLI const* lhs_pli,
                                               model::PLI const* rhs_pli) {
    std::size_t const num_rows = lhs_pli->GetRelationSize();
    ClusterSizeCounts const lhs_size_counts = GetClusterSizeCounts(lhs_pli);
    ClusterSizeCounts const rhs_size_counts = GetClusterSizeCounts(rhs_pli);

    long double expected_mutual_information = 0.L;
    for (auto const& [lhs_size, lhs_count] : lhs_size_counts) {
        for (auto const& [rhs_size, rhs_count] : rhs_size_counts) {
            expected_mutual_information +=
                    static_cast<long double>(lhs_count) * rhs_count *
                    ExpectedMutualInformationCell(num_rows, lhs_size, rhs_size);
        }
    }
    return expected_mutual_information;
}

long double CalculateConditionalEntropy(model::PLI const* lhs_pli, model::PLI const* rhs_pli,
                                        std::size_t num_rows) {
    long double conditional_entropy = 0.L;
    for (Cluster const& x : lhs_pli->GetIndex()) {
        long double const x_size = x.size();
        long double const log_x = std::log(x_size);

        std::size_t non_singleton_records = 0;
        for (Cluster const& y : rhs_pli->GetIndex()) {
            model::PositionListIndex::Cluster xy;
            std::set_intersection(x.begin(), x.end(), y.begin(), y.end(), std::back_inserter(xy));

            long double const size = xy.size();
            if (size == 0.L) continue;
            non_singleton_records += size;
            conditional_entropy -= size * (std::log(size) - log_x);
        }

        conditional_entropy += (x.size() - non_singleton_records) * log_x;
    }
    return conditional_entropy / num_rows;
}

bool IsExactFd(model::PLI const* lhs_pli, model::PLI const* rhs_pli) {
    return AFDMetricCalculator::CalculateG2Error(lhs_pli, rhs_pli, lhs_pli->GetRelationSize()) ==
           0.L;
}

long double CalculateSmoothedMarginalEntropy(ClusterSizeCounts const& size_counts,
                                             long double pseudocount,
                                             long double smoothed_num_rows) {
    long double weighted_log_sum = 0.L;
    for (auto const& [size, count] : size_counts) {
        long double const smoothed_size = size + pseudocount;
        weighted_log_sum += count * smoothed_size * std::log(smoothed_size);
    }
    return std::log(smoothed_num_rows) - weighted_log_sum / smoothed_num_rows;
}

std::size_t CalculateMaxFdHoldsRows(model::PLI const* lhs_pli, model::PLI const* rhs_pli) {
    std::size_t max_fd_holds_rows = lhs_pli->GetRelationSize() - lhs_pli->GetSize();
    std::shared_ptr<std::vector<int> const> probing_table = rhs_pli->CalculateAndGetProbingTable();
    for (Cluster const& cluster : lhs_pli->GetIndex()) {
        auto frequencies = model::PLI::CreateFrequencies(cluster, *probing_table);
        std::size_t max_fd_holds_in_cluster = 1;
        for (auto const& [rhs_value, rhs_cluster_size] : frequencies) {
            max_fd_holds_in_cluster =
                    std::max(max_fd_holds_in_cluster, static_cast<std::size_t>(rhs_cluster_size));
        }
        max_fd_holds_rows += max_fd_holds_in_cluster;
    }
    return max_fd_holds_rows;
}

long double CalculateExpectedFi(model::PLI const* lhs_pli, model::PLI const* rhs_pli,
                                long double rhs_entropy) {
    long double const expected_mutual_information =
            std::max(CalculateExpectedMutualInformation(lhs_pli, rhs_pli), 0.L);
    return expected_mutual_information / rhs_entropy;
}

struct RfiPreparation {
    long double observed_fi;
    long double expected_fi;
};

RfiPreparation PrepareRfi(model::PLI const* lhs_pli, model::PLI const* rhs_pli) {
    std::size_t const num_rows = lhs_pli->GetRelationSize();
    if (num_rows == 0 || rhs_pli->GetRelationSize() != num_rows) {
        throw std::invalid_argument("received empty or incompatible PLIs");
    }

    // The comparative study linked above assigns an AFD measure of 1 to exact FDs.
    // Return {1, 0} so both RFI variants produce 1 without calculating a correction.
    if (IsExactFd(lhs_pli, rhs_pli)) return {1.L, 0.L};

    return {AFDMetricCalculator::CalculateFI(lhs_pli, rhs_pli, num_rows),
            CalculateExpectedFi(lhs_pli, rhs_pli, rhs_pli->GetEntropy())};
}

unsigned long long CalculateG1PrimeNormalization(ColumnLayoutRelationData const& relation) {
    config::IndicesType all_indices(relation.GetNumColumns());
    std::iota(all_indices.begin(), all_indices.end(), 0);
    auto full_tuple_pli = relation.CalculatePLI(all_indices);
    return relation.GetNumTuplePairs() - full_tuple_pli->GetNepAsLong();
}

}  // namespace

AFDMetricCalculator::AFDMetricCalculator() : Algorithm() {
    RegisterOptions();
    MakeOptionsAvailable({config::kTableOpt.GetName()});
}

void AFDMetricCalculator::RegisterOptions() {
    DESBORDANTE_OPTION_USING;

    auto get_schema_cols = [this]() { return relation_->GetSchema()->GetNumColumns(); };

    RegisterOption(config::kTableOpt(&input_table_));
    RegisterOption(config::kLhsIndicesOpt(&lhs_indices_, get_schema_cols));
    RegisterOption(config::kRhsIndicesOpt(&rhs_indices_, get_schema_cols));
    RegisterOption(Option{&metric_, kMetric, kDAFDMetric});
}

void AFDMetricCalculator::MakeExecuteOptsAvailable() {
    using namespace config::names;

    MakeOptionsAvailable(
            {kMetric, config::kLhsIndicesOpt.GetName(), config::kRhsIndicesOpt.GetName()});
}

void AFDMetricCalculator::LoadDataInternal() {
    relation_ = ColumnLayoutRelationData::CreateFrom(*input_table_);

    if (relation_->GetColumnData().empty() || relation_->GetNumRows() == 0) {
        throw std::runtime_error("Got an empty dataset: AFD metric calculation is meaningless.");
    }
}

void AFDMetricCalculator::ExecuteInternal() {
    auto lhs_pli = relation_->CalculatePLI(lhs_indices_);
    auto rhs_pli = relation_->CalculatePLI(rhs_indices_);

    result_ = 1.L - CalculateError(metric_, lhs_pli.get(), rhs_pli.get(), *relation_);
}

long double AFDMetricCalculator::CalculateError(AfdMeasure metric, model::PLI const* lhs_pli,
                                                model::PLI const* rhs_pli,
                                                ColumnLayoutRelationData const& relation,
                                                model::PLI const* joint_pli) {
    auto const num_rows = relation.GetNumRows();
    std::unique_ptr<model::PLI> owned_joint_pli;
    if (joint_pli == nullptr &&
        (metric == AfdMeasure::kG1 || metric == AfdMeasure::kG1Prime || metric == AfdMeasure::kRho)) {
        owned_joint_pli = lhs_pli->Intersect(rhs_pli);
        joint_pli = owned_joint_pli.get();
    }

    switch (metric) {
        case AfdMeasure::kG2:
            return CalculateG2Error(lhs_pli, rhs_pli, num_rows);
        case AfdMeasure::kTau:
            return 1.L - CalculateTau(lhs_pli, rhs_pli);
        case AfdMeasure::kMuPlus:
            return 1.L - CalculateMuPlus(lhs_pli, rhs_pli);
        case AfdMeasure::kFi:
            return 1.L - CalculateFI(lhs_pli, rhs_pli, num_rows);
        case AfdMeasure::kG1:
            return CalculateG1Error(lhs_pli, joint_pli, relation.GetNumTuplePairs());
        case AfdMeasure::kG3:
            return 1.L - CalculateG3(lhs_pli, rhs_pli, num_rows);
        case AfdMeasure::kPdep:
            return 1.L - CalculatePdepMeasure(lhs_pli, rhs_pli);
        case AfdMeasure::kRho:
            return 1.L - CalculateRhoMeasure(lhs_pli, joint_pli);
        case AfdMeasure::kRfiPlus:
            return 1.L - CalculateRfiPlusMeasure(lhs_pli, rhs_pli);
        case AfdMeasure::kG1S:
            return 1.L - CalculateG1SMeasure(lhs_pli, rhs_pli, num_rows);
        case AfdMeasure::kRfiPrimePlus:
            return 1.L - CalculateRfiPrimePlusMeasure(lhs_pli, rhs_pli);
        case AfdMeasure::kSfi:
            return 1.L - CalculateSfiMeasure(lhs_pli, rhs_pli);
        case AfdMeasure::kG1Prime:
            return CalculateG1PrimeError(lhs_pli, joint_pli, relation);
        case AfdMeasure::kG3Prime:
            return CalculateG3PrimeError(lhs_pli, rhs_pli, num_rows);
    }
    throw std::logic_error("Unknown AFD metric");
}

long double AFDMetricCalculator::CalculateG2Error(model::PLI const* lhs_pli,
                                                  model::PLI const* rhs_pli, size_t num_rows) {
    if (num_rows <= 0) throw std::invalid_argument("received non-positive number of rows");

    auto num_error_rows = 0.L;

    auto const& lhs_clusters = lhs_pli->GetIndex();
    auto pt_shared = rhs_pli->CalculateAndGetProbingTable();
    auto const& pt = *pt_shared.get();
    for (auto const& cluster : lhs_clusters) {
        auto frequencies = model::PLI::CreateFrequencies(cluster, pt);
        auto size = cluster.size();
        if (frequencies.size() != 1 || frequencies.begin()->second != size) num_error_rows += size;
    }

    return num_error_rows / num_rows;
}

long double AFDMetricCalculator::CalculateG3(model::PLI const* lhs_pli, model::PLI const* rhs_pli,
                                             std::size_t num_rows) {
    if (num_rows <= 0) throw std::invalid_argument("received non-positive number of rows");
    return CalculateMaxFdHoldsRows(lhs_pli, rhs_pli) / static_cast<long double>(num_rows);
}

long double AFDMetricCalculator::CalculateG3PrimeError(model::PLI const* lhs_pli,
                                                       model::PLI const* rhs_pli,
                                                       std::size_t num_rows) {
    if (num_rows == 0 || lhs_pli->GetRelationSize() != num_rows ||
        rhs_pli->GetRelationSize() != num_rows) {
        throw std::invalid_argument("received empty or incompatible PLIs");
    }

    std::size_t const max_fd_holds_rows = CalculateMaxFdHoldsRows(lhs_pli, rhs_pli);
    if (max_fd_holds_rows == num_rows) return 0.L;

    std::size_t const lhs_domain_size = lhs_pli->GetNumCluster();
    return static_cast<long double>(num_rows - max_fd_holds_rows) / (num_rows - lhs_domain_size);
}

config::ErrorType AFDMetricCalculator::CalculateRhoMeasure(model::PLI const* x_pli,
                                                           model::PLI const* xa_pli) {
    auto calculate_dom = [](model::PLI const* pli) {
        auto index = pli->GetIndex();
        size_t dom = index.size();

        std::size_t cluster_rows_count = 0;
        for (Cluster const& cluster : index) {
            cluster_rows_count += cluster.size();
        }

        std::size_t unique_rows = pli->GetRelationSize() - cluster_rows_count;
        dom += unique_rows;
        return static_cast<config::ErrorType>(dom);
    };

    config::ErrorType dom_x = calculate_dom(x_pli);
    config::ErrorType dom_xa = calculate_dom(xa_pli);
    return dom_x / dom_xa;
}

long double AFDMetricCalculator::CalculatePdepSelf(model::PLI const* x_pli) {
    size_t n = x_pli->GetRelationSize();
    config::ErrorType sum = 0;
    std::size_t cluster_rows_count = 0;
    std::deque<Cluster> const& x_index = x_pli->GetIndex();
    for (Cluster const& x_cluster : x_index) {
        cluster_rows_count += x_cluster.size();
        sum += x_cluster.size() * x_cluster.size();
    }
    std::size_t unique_rows = x_pli->GetRelationSize() - cluster_rows_count;
    sum += unique_rows;
    return static_cast<config::ErrorType>(sum / (n * n));
}

long double AFDMetricCalculator::CalculatePdepMeasure(model::PLI const* x_pli,
                                                      model::PLI const* a_pli) {
    size_t n = x_pli->GetRelationSize();
    config::ErrorType sum = n - x_pli->GetSize();
    std::shared_ptr<std::vector<int> const> const a_prob = a_pli->CalculateAndGetProbingTable();

    for (Cluster const& x_cluster : x_pli->GetIndex()) {
        config::ErrorType x_cluster_size = x_cluster.size();
        std::unordered_map<int, unsigned> frequencies;
        size_t singleton_records = 0;

        for (int tuple_index : x_cluster) {
            int const value_id = (*a_prob)[tuple_index];
            if (value_id == model::PLI::kSingletonValueId) {
                ++singleton_records;
            } else {
                ++frequencies[value_id];
            }
        }

        for (auto const& [_, count] : frequencies) {
            sum += static_cast<config::ErrorType>(count) * count / x_cluster_size;
        }

        // Singleton A values represent distinct joint clusters of size one.
        sum += static_cast<config::ErrorType>(singleton_records) / x_cluster_size;
    }

    return sum / n;
}

long double AFDMetricCalculator::CalculateTau(model::PLI const* lhs_pli,
                                              model::PLI const* rhs_pli) {
    auto p1 = CalculatePdepSelf(rhs_pli);
    if (p1 == 1) return 1;

    auto p2 = CalculatePdepMeasure(lhs_pli, rhs_pli);

    return (p2 - p1) / (1 - p1);
}

long double AFDMetricCalculator::CalculateMuPlus(model::PLI const* x_pli, model::PLI const* a_pli) {
    config::ErrorType pdep_y = CalculatePdepSelf(a_pli);
    if (pdep_y == 1) return 1;

    config::ErrorType pdep_xy = CalculatePdepMeasure(x_pli, a_pli);

    size_t n = x_pli->GetRelationSize();
    size_t k = x_pli->GetNumCluster();

    if (k == n) return 1;

    config::ErrorType mu = 1 - (1 - pdep_xy) / (1 - pdep_y) * (n - 1) / (n - k);
    return std::max(0., mu);
}

long double AFDMetricCalculator::CalculateFI(model::PLI const* lhs_pli, model::PLI const* rhs_pli,
                                             size_t num_rows) {
    if (num_rows <= 0) throw std::invalid_argument("received non-positive number of rows");

    if (rhs_pli->GetNumCluster() < 2) {
        return 0.L;
    }

    long double const entropy = rhs_pli->GetEntropy();
    long double const conditional_entropy = CalculateConditionalEntropy(lhs_pli, rhs_pli, num_rows);
    return (entropy - conditional_entropy) / entropy;
}

long double AFDMetricCalculator::CalculateG1SMeasure(model::PLI const* lhs_pli,
                                                     model::PLI const* rhs_pli,
                                                     std::size_t num_rows) {
    if (num_rows == 0 || lhs_pli->GetRelationSize() != num_rows ||
        rhs_pli->GetRelationSize() != num_rows) {
        throw std::invalid_argument("received empty or incompatible PLIs");
    }

    long double const conditional_entropy = CalculateConditionalEntropy(lhs_pli, rhs_pli, num_rows);
    return std::max(1.L - conditional_entropy, 0.L);
}

long double AFDMetricCalculator::CalculateRfiPlusMeasure(model::PLI const* lhs_pli,
                                                         model::PLI const* rhs_pli) {
    auto const [observed_fi, expected_fi] = PrepareRfi(lhs_pli, rhs_pli);
    return std::max(observed_fi - expected_fi, 0.L);
}

long double AFDMetricCalculator::CalculateRfiPrimePlusMeasure(model::PLI const* lhs_pli,
                                                              model::PLI const* rhs_pli) {
    auto const [observed_fi, expected_fi] = PrepareRfi(lhs_pli, rhs_pli);
    long double const normalization = 1.L - expected_fi;
    if (normalization <= 0.L) return 0.L;
    return std::clamp((observed_fi - expected_fi) / normalization, 0.L, 1.L);
}

long double AFDMetricCalculator::CalculateSfiMeasure(model::PLI const* lhs_pli,
                                                     model::PLI const* rhs_pli) {
    std::size_t const num_rows = lhs_pli->GetRelationSize();
    if (num_rows == 0 || rhs_pli->GetRelationSize() != num_rows) {
        throw std::invalid_argument("received empty or incompatible PLIs");
    }

    // The comparative study linked above assigns an AFD measure of 1 to exact FDs.
    // Return before smoothing, which adds missing LHS-RHS combinations and can
    // make an exact dependency appear inexact.
    if (IsExactFd(lhs_pli, rhs_pli)) return 1.L;

    std::size_t const lhs_domain_size = lhs_pli->GetNumCluster();
    std::size_t const rhs_domain_size = rhs_pli->GetNumCluster();
    long double const smoothed_num_rows =
            num_rows + kSfiAlpha * static_cast<long double>(lhs_domain_size) * rhs_domain_size;

    long double const lhs_entropy = CalculateSmoothedMarginalEntropy(
            GetClusterSizeCounts(lhs_pli), kSfiAlpha * rhs_domain_size, smoothed_num_rows);
    long double const rhs_entropy = CalculateSmoothedMarginalEntropy(
            GetClusterSizeCounts(rhs_pli), kSfiAlpha * lhs_domain_size, smoothed_num_rows);

    std::unique_ptr<model::PLI> joint_pli = lhs_pli->Intersect(rhs_pli);
    ClusterSizeCounts const joint_size_counts = GetClusterSizeCounts(joint_pli.get());
    long double joint_weighted_log_sum = 0.L;
    for (auto const& [size, count] : joint_size_counts) {
        long double const smoothed_size = size + kSfiAlpha;
        joint_weighted_log_sum += count * smoothed_size * std::log(smoothed_size);
    }

    long double const cartesian_size = static_cast<long double>(lhs_domain_size) * rhs_domain_size;
    long double const absent_cells = cartesian_size - joint_pli->GetNumCluster();
    joint_weighted_log_sum += absent_cells * kSfiAlpha * std::log(kSfiAlpha);
    long double const joint_entropy =
            std::log(smoothed_num_rows) - joint_weighted_log_sum / smoothed_num_rows;
    long double const conditional_entropy = joint_entropy - lhs_entropy;

    if (rhs_entropy <= 0.L) return 0.L;
    return std::clamp((rhs_entropy - conditional_entropy) / rhs_entropy, 0.L, 1.L);
}

config::ErrorType AFDMetricCalculator::CalculateZeroAryG1(ColumnData const* rhs,
                                                          unsigned long long num_tuple_pairs) {
    // "g1 zero-ary" variant for empty-LHS FDs (->A). TANE needs this to evaluate
    // constant-column candidates before building the lattice. It does not require
    // intersecting with an LHS PLI, unlike CalculateG1Error below.
    // TODO: Return zero for zero-pair inputs. Infinity currently rejects these
    // candidates at every supported threshold, even though the FD holds exactly.
    if (num_tuple_pairs == 0) return std::numeric_limits<config::ErrorType>::infinity();
    return 1 - rhs->GetPositionListIndex()->GetNepAsLong() /
                       static_cast<config::ErrorType>(num_tuple_pairs);
}

config::ErrorType AFDMetricCalculator::CalculateG1Error(model::PLI const* lhs_pli,
                                                        model::PLI const* joint_pli,
                                                        unsigned long long num_tuple_pairs) {
    // Normalize unordered violating pairs by n * (n - 1) / 2.
    // This preserves the existing implementation; the comparative study linked
    // above instead normalizes ordered violating pairs by n * n.
    // TODO: Return zero for zero-pair inputs. Infinity currently rejects these
    // candidates at every supported threshold, even though the FD holds exactly.
    if (num_tuple_pairs == 0) return std::numeric_limits<config::ErrorType>::infinity();
    return static_cast<config::ErrorType>((lhs_pli->GetNepAsLong() - joint_pli->GetNepAsLong()) /
                                          static_cast<config::ErrorType>(num_tuple_pairs));
}

config::ErrorType AFDMetricCalculator::CalculateG1PrimeError(
        model::PLI const* lhs_pli, model::PLI const* joint_pli,
        ColumnLayoutRelationData const& relation) {
    return CalculateG1PrimeError(lhs_pli, joint_pli, CalculateG1PrimeNormalization(relation));
}

config::ErrorType AFDMetricCalculator::CalculateZeroAryG1Prime(
        ColumnData const* rhs, ColumnLayoutRelationData const& relation) {
    return CalculateZeroAryG1Prime(rhs, relation.GetNumTuplePairs(),
                                   CalculateG1PrimeNormalization(relation));
}

config::ErrorType AFDMetricCalculator::CalculateG1PrimeError(model::PLI const* lhs_pli,
                                                             model::PLI const* joint_pli,
                                                             unsigned long long normalization) {
    unsigned long long const violating_pairs = lhs_pli->GetNepAsLong() - joint_pli->GetNepAsLong();
    if (violating_pairs == 0) return 0.L;
    if (normalization == 0) {
        throw std::invalid_argument("received zero G1-prime normalization for a non-exact FD");
    }
    return violating_pairs / static_cast<config::ErrorType>(normalization);
}

config::ErrorType AFDMetricCalculator::CalculateZeroAryG1Prime(ColumnData const* rhs,
                                                               unsigned long long num_tuple_pairs,
                                                               unsigned long long normalization) {
    unsigned long long const violating_pairs =
            num_tuple_pairs - rhs->GetPositionListIndex()->GetNepAsLong();
    if (violating_pairs == 0) return 0.L;
    if (normalization == 0) {
        throw std::invalid_argument("received zero G1-prime normalization for a non-exact FD");
    }
    return violating_pairs / static_cast<config::ErrorType>(normalization);
}

}  // namespace algos::afd_metric_calculator
