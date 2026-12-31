#include "ga_rfd.h"

#include <algorithm>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <limits>
#include <numeric>
#include <random>
#include <ranges>
#include <string>
#include <unordered_set>

#include "core/algorithms/rfd/distance_metric.h"
#include "core/config/descriptions.h"
#include "core/config/exceptions.h"
#include "core/config/names.h"
#include "core/config/option_using.h"
#include "core/config/tabular_data/input_table/option.h"
#include "core/util/custom_metric/custom_metric.h"
#include "core/util/logger.h"

namespace {

constexpr std::size_t kMaxAttributes = 32;
constexpr std::size_t kCrossoverReserveSlack = 200;

int FirstSetBitIndex(algos::rfd::AttributeMask value) noexcept {
    return value == 0 ? -1 : static_cast<int>(std::countr_zero(value));
}

bool IsBitSet(algos::rfd::LHS_Mask mask, std::size_t bit_idx) noexcept {
    return (mask & (1u << bit_idx)) != 0;
}

}  // namespace

namespace algos::rfd {

GaRfd::GaRfd() {
    using namespace config::names;
    RegisterOptions();
    MakeOptionsAvailable({config::kTableOpt.GetName()});
}

void GaRfd::MakeExecuteOptsAvailable() {
    using namespace config::names;
    MakeOptionsAvailable({kRfdMinSimilarity, kMinimumConfidence, kPopulationSize,
                          kRfdMaxGenerations, kCrossoverProbability, kRfdMutationProbability,
                          kRfdIncludeKeyRfds, kSeed, kCustomMetrics, kCacheMaxSize});
}

void GaRfd::RegisterOptions() {
    DESBORDANTE_OPTION_USING;

    auto get_num_columns = [this]() { return input_table_->GetNumberOfColumns(); };

    auto check_probability_range = [](std::string option_name) {
        return [option_name = std::move(option_name)](double value) {
            if (!(0.0 <= value && value <= 1.0)) {
                throw config::ConfigurationError("Option \"" + option_name +
                                                 "\" must be in [0, 1], got " +
                                                 std::to_string(value));
            }
        };
    };
    auto check_population_size = [](std::size_t population_size) {
        if (population_size == 0)
            throw config::ConfigurationError("population_size must be positive");
    };
    auto default_metrics = [get_num_columns]() {
        return config::CustomMetricsOptionType(get_num_columns(), EqualityMetric());
    };
    auto normalize_metrics = [](config::CustomMetricsOptionType& metrics) {
        std::ranges::replace_if(metrics, std::logical_not{}, EqualityMetric());
    };
    auto check_metrics = [get_num_columns](config::CustomMetricsOptionType const& metrics) {
        if (metrics.size() != get_num_columns()) {
            throw config::ConfigurationError("Expected " + std::to_string(get_num_columns()) +
                                             " user-defined metrics, got " +
                                             std::to_string(metrics.size()));
        }
    };
    auto default_min_similarity = [get_num_columns]() {
        return std::vector<double>(get_num_columns(), 1.0);
    };
    auto normalize_min_similarity = [get_num_columns](std::vector<double>& similarities) {
        if (similarities.size() == 1) {
            double const value = similarities.front();
            similarities.assign(get_num_columns(), value);
        }
    };
    auto check_min_similarity = [get_num_columns](std::vector<double> const& similarities) {
        if (!std::ranges::all_of(similarities,
                                 [](double value) { return 0.0 <= value && value <= 1.0; })) {
            throw config::ConfigurationError("min_similarity values must be in [0, 1]");
        }
        if (similarities.size() != get_num_columns()) {
            throw config::ConfigurationError(
                    "min_similarity size must be 1 or match the number of attributes");
        }
    };

    RegisterOption(config::kTableOpt(&input_table_));
    RegisterOption(Option<config::CustomMetricsOptionType>{
            &metrics_, kCustomMetrics, kDCustomMetrics,
            Option<config::CustomMetricsOptionType>::DefaultFunc(default_metrics)}
                           .SetNormalizeFunc(normalize_metrics)
                           .SetValueCheck(check_metrics));
    RegisterOption(Option<std::vector<double>>{
            &min_similarity_, kRfdMinSimilarity, kDRfdMinSimilarity,
            Option<std::vector<double>>::DefaultFunc(default_min_similarity)}
                           .SetNormalizeFunc(normalize_min_similarity)
                           .SetValueCheck(check_min_similarity));
    RegisterOption(
            Option{&min_confidence_, kMinimumConfidence, kDMinimumConfidence, 1.0}.SetValueCheck(
                    check_probability_range(kMinimumConfidence)));
    RegisterOption(Option{&max_population_size_, kPopulationSize, kDPopulationSize,
                          static_cast<std::size_t>(1024)}
                           .SetValueCheck(check_population_size));
    RegisterOption(Option{&max_generations_, kRfdMaxGenerations, kDRfdMaxGenerations,
                          static_cast<std::size_t>(32)});
    RegisterOption(
            Option{&crossover_probability_, kCrossoverProbability, kDRfdCrossoverProbability, 1.0}
                    .SetValueCheck(check_probability_range(kCrossoverProbability)));
    RegisterOption(
            Option{&mutation_probability_, kRfdMutationProbability, kDRfdMutationProbability, 1.0}
                    .SetValueCheck(check_probability_range(kRfdMutationProbability)));
    RegisterOption(Option{&include_key_rfds_, kRfdIncludeKeyRfds, kDRfdIncludeKeyRfds, true});
    RegisterOption(
            Option{&seed_, kSeed, kDSeed, static_cast<std::uint32_t>(std::random_device{}())});
    RegisterOption(Option{&cache_max_size_, kCacheMaxSize, kDCacheMaxSize,
                          static_cast<std::size_t>(10000)});
}

void GaRfd::LoadDataInternal() {
    typed_relation_ = model::ColumnLayoutTypedRelationData::CreateFrom(*input_table_, true);
    input_table_->Reset();

    num_attributes_ = typed_relation_->GetNumColumns();
    num_rows_ = typed_relation_->GetNumRows();
    if (num_attributes_ < 2)
        throw config::ConfigurationError("GA-RFD requires at least 2 attributes");
    if (num_attributes_ > kMaxAttributes)
        throw config::ConfigurationError("GA-RFD supports at most " +
                                         std::to_string(kMaxAttributes) + " attributes");
    if (num_rows_ < 2) throw config::ConfigurationError("GA-RFD requires at least 2 rows");
    full_mask_ = num_attributes_ == std::numeric_limits<AttributeMask>::digits
                         ? std::numeric_limits<AttributeMask>::max()
                         : (1u << num_attributes_) - 1;

    total_pairs_ = num_rows_ * (num_rows_ - 1) / 2;
}

Individual GaRfd::MakeIndividual(LHS_Mask lhs_mask, RHS_Index rhs_index) {
    assert(lhs_mask != 0);
    assert(!IsBitSet(lhs_mask, rhs_index));
    return Individual{lhs_mask, rhs_index, 0.0, 0.0};
}

bool GaRfd::IsKey(Individual const& individual) noexcept {
    return individual.support == 0.0;
}

void GaRfd::BuildTypedMetrics() {
    auto const& column_data = typed_relation_->GetColumnData();
    typed_metrics_.clear();
    typed_metrics_.reserve(num_attributes_);
    for (std::size_t attribute = 0; attribute < num_attributes_; ++attribute) {
        auto const& column = column_data[attribute];
        typed_metrics_.push_back(metrics_[attribute]->SetType(
                &column.GetType(), input_table_->GetColumnName(attribute)));
    }
}

void GaRfd::BuildMatchBitsets() {
    support_cache_ = std::make_unique<util::LRUCache<AttributeMask, std::size_t>>(cache_max_size_);

    similar_pair_bits_.clear();
    similar_pair_bits_.reserve(num_attributes_);

    auto const& column_data = typed_relation_->GetColumnData();
    for (std::size_t attribute = 0; attribute < num_attributes_; ++attribute) {
        auto const& column = column_data[attribute];
        boost::dynamic_bitset<std::uint64_t> bits(total_pairs_);
        // Core uses distances internally; the user-facing threshold is a
        // similarity in [0, 1], so distance threshold is 1 - similarity
        double const min_sim = min_similarity_[attribute];
        auto const& typed_metric = *typed_metrics_[attribute];

        // NULLs and empty values never count as matching
        std::vector<bool> valid(num_rows_);
        for (std::size_t row = 0; row < num_rows_; ++row) {
            valid[row] = !column.IsNullOrEmpty(row);
        }

        std::size_t pair_index = 0;

        for (std::size_t first_row = 0; first_row < num_rows_; ++first_row) {
            std::byte const* first_value = valid[first_row] ? column.GetValue(first_row) : nullptr;
            for (std::size_t second_row = first_row + 1; second_row < num_rows_; ++second_row) {
                bool match = false;
                if (first_value != nullptr && valid[second_row]) {
                    double const dist = typed_metric(first_value, column.GetValue(second_row));
                    match = (dist + min_sim <= 1.0);
                }

                if (match) {
                    bits.set(pair_index);
                }
                ++pair_index;
            }
        }
        similar_pair_bits_.push_back(std::move(bits));
        LOG_INFO("Finished attribute {} match bitset", attribute);
    }
    LOG_INFO("Match bitsets built for {} attributes", num_attributes_);
}

std::size_t GaRfd::ComputeSupport(AttributeMask attributes_mask) {
    if (auto cached = support_cache_->Get(attributes_mask)) return *cached;

    if (attributes_mask == 0) [[unlikely]] {
        support_cache_->Put(0, total_pairs_);
        return total_pairs_;
    }

    AttributeMask remaining_mask = attributes_mask;
    int first_attribute = FirstSetBitIndex(remaining_mask);
    if (first_attribute < 0) [[unlikely]] {
        support_cache_->Put(attributes_mask, 0);
        return 0;
    }

    boost::dynamic_bitset<std::uint64_t> const& first_bits = similar_pair_bits_[first_attribute];

    if (first_bits.empty()) [[unlikely]] {
        support_cache_->Put(attributes_mask, 0);
        return 0;
    }

    if ((attributes_mask & (attributes_mask - 1)) == 0u) {
        std::size_t const support = first_bits.count();
        support_cache_->Put(attributes_mask, support);
        LOG_DEBUG("Support for mask {:0{}b} = {}", attributes_mask, num_attributes_, support);
        return support;
    }

    compute_buffer_ = first_bits;

    remaining_mask &= remaining_mask - 1;
    while (remaining_mask != 0) {
        int attribute = FirstSetBitIndex(remaining_mask);
        boost::dynamic_bitset<std::uint64_t> const& other_bits = similar_pair_bits_[attribute];
        compute_buffer_ &= other_bits;
        if (compute_buffer_.none()) [[unlikely]] {
            support_cache_->Put(attributes_mask, 0);
            return 0;
        }
        remaining_mask &= remaining_mask - 1;
    }

    std::size_t const support = compute_buffer_.count();

    support_cache_->Put(attributes_mask, support);
    LOG_DEBUG("Support for mask {:0{}b} = {}", attributes_mask, num_attributes_, support);
    return support;
}

Individual GaRfd::Evaluate(Individual const& individual) {
    LHS_Mask const lhs_mask = individual.lhs_mask;
    RHS_Index const rhs_index = individual.rhs_index;

    std::size_t const count_lhs = ComputeSupport(lhs_mask);
    if (count_lhs == 0) [[unlikely]] {
        return {lhs_mask, rhs_index, 0.0, 1.0};
    }

    AttributeMask const both_mask = lhs_mask | (1u << rhs_index);
    std::size_t const count_both = ComputeSupport(both_mask);

    double const confidence = static_cast<double>(count_both) / count_lhs;
    double const support_lhs = static_cast<double>(count_lhs) / total_pairs_;
    return {lhs_mask, rhs_index, support_lhs, confidence};
}

void GaRfd::EvaluatePopulation(Population& population, Population& keys) {
    auto it = population.begin();
    while (it != population.end()) {
        auto node = population.extract(it++);
        if (node.empty()) continue;
        node.value() = Evaluate(node.value());
        if (IsKey(node.value())) {
            if (include_key_rfds_) keys.insert(node.value());
            continue;
        }
        population.insert(std::move(node));
    }
}

bool GaRfd::AllConfidencesAboveThreshold(Population const& population) const {
    assert(!population.empty());
    return std::ranges::all_of(population, [this](Individual const& individual) {
        return individual.confidence >= min_confidence_;
    });
}

double GaRfd::Fitness(double confidence) const noexcept {
    return confidence >= min_confidence_ ? 1.0 : confidence / min_confidence_;
}

bool GaRfd::IsMinimalKey(LHS_Mask lhs_mask) {
    LHS_Mask remaining = lhs_mask;
    while (remaining != 0) {
        LHS_Mask const bit = remaining & (~remaining + 1);
        if (ComputeSupport(lhs_mask ^ bit) == 0) return false;
        remaining &= remaining - 1;
    }
    return true;
}

Population GaRfd::InitializePopulation(std::mt19937& random_generator) const {
    Population population;
    population.reserve(max_population_size_);

    std::uniform_int_distribution<unsigned> rhs_dist(0, num_attributes_ - 1);
    std::uniform_int_distribution<unsigned> lhs_size_dist(1, num_attributes_ - 1);
    std::uniform_int_distribution<unsigned> shuffle_dist;

    std::vector<uint8_t> all_indices(num_attributes_);
    std::iota(all_indices.begin(), all_indices.end(), 0);

    std::vector<uint8_t> pool(num_attributes_);
    uint8_t const last_index = static_cast<uint8_t>(num_attributes_ - 1);

    std::size_t attempts = 0;
    while (population.size() < max_population_size_ && attempts++ < max_population_size_ * 2 + 1) {
        uint8_t const rhs_index = static_cast<uint8_t>(rhs_dist(random_generator));
        uint8_t const lhs_size = static_cast<uint8_t>(lhs_size_dist(random_generator));

        std::memcpy(pool.data(), all_indices.data(), num_attributes_ * sizeof(uint8_t));

        std::swap(pool[rhs_index], pool[last_index]);

        for (uint8_t position = 0; position < lhs_size; ++position) {
            using ParamType = std::uniform_int_distribution<unsigned>::param_type;
            uint8_t swap_position = static_cast<uint8_t>(
                    shuffle_dist(random_generator, ParamType(position, last_index - 1)));
            std::swap(pool[position], pool[swap_position]);
        }

        LHS_Mask lhs_mask = 0;
        for (uint8_t position = 0; position < lhs_size; ++position) {
            lhs_mask |= (1u << pool[position]);
        }

        population.insert(MakeIndividual(lhs_mask, rhs_index));
    }
    return population;
}

Population GaRfd::Select(Population const& population, std::mt19937& random_generator) const {
    Population selected;
    selected.reserve(population.size());

    std::uniform_real_distribution<double> uniform01(0.0, 1.0);

    Individual const* best_individual = nullptr;
    double best_confidence = -1.0;

    for (auto const& individual : population) {
        if (individual.confidence > best_confidence) {
            best_confidence = individual.confidence;
            best_individual = &individual;
        }

        if (uniform01(random_generator) < Fitness(individual.confidence)) {
            selected.emplace(individual);
        }
    }

    if (selected.empty()) {
        selected.emplace(*best_individual);
    }

    return selected;
}

Population GaRfd::Crossover(Population const& selected, std::mt19937& random_generator) const {
    Population offspring;
    std::size_t const selected_size = selected.size();
    if (selected_size < 2) return offspring;

    offspring.reserve(std::min(selected_size * (selected_size - 1),
                               max_population_size_ + kCrossoverReserveSlack));

    std::uniform_real_distribution<double> uniform01(0.0, 1.0);
    std::bernoulli_distribution coin(0.5);

    for (auto first = selected.begin(); first != selected.end(); ++first) {
        for (auto second = std::next(first); second != selected.end(); ++second) {
            if (uniform01(random_generator) >= crossover_probability_) continue;

            Individual const& parent_first = *first;
            Individual const& parent_second = *second;

            LHS_Mask mask_first = parent_first.lhs_mask;
            LHS_Mask mask_second = parent_second.lhs_mask;
            RHS_Index rhs_first = parent_first.rhs_index;
            RHS_Index rhs_second = parent_second.rhs_index;

            LHS_Mask differing_bits = mask_first ^ mask_second;
            if (differing_bits != 0) {
                int differing_count = std::popcount(differing_bits);
                int swaps_count = differing_count > 0
                                          ? std::uniform_int_distribution<int>(
                                                    1, differing_count)(random_generator)
                                          : 0;
                while (swaps_count-- > 0) {
                    LHS_Mask bit = differing_bits & (~differing_bits + 1);
                    mask_first ^= bit;
                    mask_second ^= bit;
                    differing_bits &= differing_bits - 1;
                }
            }

            if (rhs_first != rhs_second && coin(random_generator)) std::swap(rhs_first, rhs_second);

            if (mask_first != 0 && !IsBitSet(mask_first, rhs_first))
                offspring.insert(MakeIndividual(mask_first, rhs_first));
            if (mask_second != 0 && !IsBitSet(mask_second, rhs_second))
                offspring.insert(MakeIndividual(mask_second, rhs_second));
        }
    }
    return offspring;
}

Population GaRfd::Mutate(Population const& population, std::mt19937& random_generator) const {
    Population mutated;
    mutated.reserve(population.size());

    std::uniform_real_distribution<double> uniform01(0.0, 1.0);
    std::uniform_int_distribution<unsigned> mutation_kind_dist(0, 2);

    for (auto const& individual : population) {
        if (uniform01(random_generator) >= mutation_probability_) {
            mutated.insert(individual);
            continue;
        }

        LHS_Mask lhs_mask = individual.lhs_mask;
        RHS_Index rhs_index = individual.rhs_index;

        // Attributes that may be toggled by the mutation: not in the lhs and
        // not the rhs. If this is zero, case 1 and 2 have nothing to do
        AttributeMask const candidate_bits = full_mask_ & ~lhs_mask & ~(1u << rhs_index);

        bool was_mutated = false;
        switch (mutation_kind_dist(random_generator)) {
            // shrink the lhs: drop one randomly chosen set bit
            case 0: {
                if (lhs_mask == 0) break;
                std::uniform_int_distribution<std::size_t> bit_dist(0, num_attributes_ - 1);
                while (true) {
                    std::size_t const bit_to_drop = bit_dist(random_generator);
                    if (IsBitSet(lhs_mask, bit_to_drop)) {
                        lhs_mask &= ~(1u << bit_to_drop);
                        break;
                    }
                }
                was_mutated = true;
                break;
            }
            // grow the lhs: add one randomly chosen candidate bit
            case 1: {
                if (candidate_bits == 0) break;
                int const rank = std::uniform_int_distribution<int>(
                        0, std::popcount(candidate_bits) - 1)(random_generator);
                AttributeMask bits = candidate_bits;
                for (int i = 0; i < rank; ++i) {
                    bits &= bits - 1;  // clear lowest set bit
                }
                lhs_mask |= (bits & (~bits + 1));  // lowest set bit of `bits`
                was_mutated = true;
                break;
            }
            // relocate the rhs to a randomly chosen candidate bit.
            // The old rhs bit is not added to the lhs; it just stops being
            // the rhs
            case 2: {
                if (candidate_bits == 0) break;
                int const rank = std::uniform_int_distribution<int>(
                        0, std::popcount(candidate_bits) - 1)(random_generator);
                AttributeMask bits = candidate_bits;
                for (int i = 0; i < rank; ++i) {
                    bits &= bits - 1;  // clear lowest set bit
                }
                rhs_index = static_cast<RHS_Index>(
                        std::countr_zero(bits & (~bits + 1)));  // lowest set bit of `bits`
                was_mutated = true;
                break;
            }
            default: {
                assert(false);
                __builtin_unreachable();
            }
        }
        // Keep the individual only if it is a valid rule: lhs non-empty and
        // rhs not already in the lhs
        if (was_mutated && lhs_mask != 0 && !IsBitSet(lhs_mask, rhs_index))
            mutated.insert(MakeIndividual(lhs_mask, rhs_index));
        else
            mutated.insert(individual);
    }
    return mutated;
}

std::vector<RFD> GaRfd::Finalize(Population const& population, Population const& keys) {
    std::vector<RFD> candidates;
    candidates.reserve(population.size() + keys.size());

    auto make_rfd = [this](Individual const& individual) {
        RFD rfd;
        rfd.support = individual.support;
        rfd.confidence = individual.confidence;
        rfd.rhs_index = individual.rhs_index;
        rfd.schema = typed_relation_->GetSharedPtrSchema();
        for (std::size_t attribute = 0; attribute < num_attributes_; ++attribute) {
            if (!IsBitSet(individual.lhs_mask, attribute)) continue;
            rfd.lhs_indices.push_back(attribute);
        }
        return rfd;
    };

    for (auto const& individual : population) {
        if (individual.confidence < min_confidence_) continue;
        candidates.push_back(make_rfd(individual));
    }

    if (include_key_rfds_) {
        for (auto const& individual : keys) {
            if (!IsMinimalKey(individual.lhs_mask)) continue;
            candidates.push_back(make_rfd(individual));
        }
    }

    // A rule is redundant if another reported rule has the same RHS and a
    // smaller LHS. LHS indices are built in ascending order, so
    // std::ranges::includes can be used
    std::vector<RFD> result;
    result.reserve(candidates.size());
    for (RFD const& rfd : candidates) {
        bool const subsumed = std::ranges::any_of(candidates, [&rfd](RFD const& other) {
            if (other.rhs_index != rfd.rhs_index) return false;
            if (other.lhs_indices.size() >= rfd.lhs_indices.size()) return false;
            return std::ranges::includes(rfd.lhs_indices, other.lhs_indices);
        });
        if (!subsumed) result.push_back(rfd);
    }

    LOG_INFO("Finalized {} unique RFDs", result.size());
    return result;
}

void GaRfd::ExecuteInternal() {
    BuildTypedMetrics();
    LOG_INFO("Build match bitsets...");
    BuildMatchBitsets();

    std::mt19937 random_generator(seed_);

    Population keys;
    Population population = InitializePopulation(random_generator);
    EvaluatePopulation(population, keys);

    for (std::size_t generation = 0; generation < max_generations_; ++generation) {
        LOG_INFO("Generation {}/{} (pop size: {})", generation + 1, max_generations_,
                 population.size());

        if (population.size() >= max_population_size_ && AllConfidencesAboveThreshold(population)) {
            LOG_INFO("All individuals satisfy confidence threshold - stopping early");
            break;
        }
        if (population.empty()) {
            LOG_INFO("Population is empty, stopping evolution");
            break;
        }
        population = Select(population, random_generator);

        Population offspring = Crossover(population, random_generator);
        Population mutated = Mutate(population, random_generator);

        population.insert(offspring.begin(), offspring.end());
        population.insert(mutated.begin(), mutated.end());

        EvaluatePopulation(population, keys);

        if (population.size() > max_population_size_) {
            std::vector<Individual> cut(population.begin(), population.end());

            std::ranges::nth_element(cut, cut.begin() + max_population_size_, std::greater{},
                                     &Individual::confidence);
            cut.resize(max_population_size_);

            population = {cut.begin(), cut.end()};
        }
    }
    discovered_ = Finalize(population, keys);
    std::sort(discovered_.begin(), discovered_.end());
}

void GaRfd::ResetState() {
    discovered_.clear();
    support_cache_.reset();
}

}  // namespace algos::rfd
