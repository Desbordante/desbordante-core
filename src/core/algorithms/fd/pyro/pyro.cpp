#include "core/algorithms/fd/pyro/pyro.h"

#include <mutex>
#include <thread>

#include "core/algorithms/fd/pyrocommon/core/fd_g1_strategy.h"
#include "core/config/error/option.h"
#include "core/config/max_lhs/option.h"
#include "core/config/names_and_descriptions.h"
#include "core/config/option_using.h"
#include "core/config/thread_number/option.h"
#include "core/util/logger.h"

namespace algos {

Pyro::Pyro() : PliBasedFDAlgorithm() {
    RegisterOptions();
    fd_consumer_ = [this](auto const& fd) {
        this->DiscoverFd(fd);
        this->FDAlgorithm::RegisterFd(relation_->GetSchema()->GetVertical(fd.lhs_),
                                      *relation_->GetSchema()->GetColumn(fd.rhs_),
                                      relation_->GetSharedPtrSchema());
    };
    ucc_consumer_ = nullptr;
}

void Pyro::RegisterOptions() {
    DESBORDANTE_OPTION_USING;

    RegisterOption(config::kErrorOpt(&parameters_.max_ucc_error));
    RegisterOption(config::kThreadNumberOpt(&parameters_.parallelism));
    RegisterOption(Option{&parameters_.seed, kSeed, kDSeed, 0});
}

void Pyro::MakeExecuteOptsAvailableFDInternal() {
    using namespace config::names;
    MakeOptionsAvailable({config::kErrorOpt.GetName(), config::kThreadNumberOpt.GetName(), kSeed});
}

void Pyro::ResetStateFd() {
    search_spaces_.clear();
}

void Pyro::ExecuteInternal() {
    auto schema = relation_->GetSchema();

    auto profiling_context = std::make_unique<ProfilingContext>(
            parameters_, relation_.get(), ucc_consumer_, fd_consumer_, caching_method_,
            eviction_method_, caching_method_value_);

    std::function<bool(DependencyCandidate const&, DependencyCandidate const&)> launch_pad_order;
    if (parameters_.launch_pad_order == "arity") {
        launch_pad_order = DependencyCandidate::FullArityErrorComparator;
    } else if (parameters_.launch_pad_order == "error") {
        launch_pad_order = DependencyCandidate::FullErrorArityComparator;
    } else {
        throw std::runtime_error("Unknown comparator type");
    }

    int next_id = 0;
    for (model::ColumnIndex rhs_column_index = 0; rhs_column_index != schema->GetNumColumns();
         ++rhs_column_index) {
        std::unique_ptr<DependencyStrategy> strategy;
        if (parameters_.ucc_error_measure == "g1prime") {
            strategy = std::make_unique<FdG1Strategy>(rhs_column_index, parameters_.max_ucc_error,
                                                      parameters_.error_dev);
        } else {
            throw std::runtime_error("Unknown key error measure.");
        }
        search_spaces_.push_back(std::make_unique<SearchSpace>(next_id++, std::move(strategy),
                                                               schema, launch_pad_order));
    }

    unsigned int total_error_calc_count = 0;

    auto const work_on_search_space = [this](std::list<std::unique_ptr<SearchSpace>>& search_spaces,
                                             ProfilingContext* profiling_context,
                                             [[maybe_unused]] int id) {
        while (true) {
            std::unique_ptr<SearchSpace> polled_space;
            {
                std::scoped_lock<std::mutex> lock(search_spaces_mutex_);
                if (search_spaces.empty()) {
                    break;
                }
                polled_space = std::move(search_spaces.front());
                search_spaces.pop_front();
            }
            LOG_TRACE("Thread {} got SearchSpace", id);
            polled_space->SetContext(profiling_context);
            polled_space->EnsureInitialized();
            polled_space->Discover();
        }
    };

    std::vector<std::thread> threads;
    for (int i = 0; i < parameters_.parallelism; i++) {
        threads.emplace_back(work_on_search_space, std::ref(search_spaces_),
                             profiling_context.get(), i);
    }

    for (int i = 0; i < parameters_.parallelism; i++) {
        threads[i].join();
    }

    LOG_INFO("Error calculation count: {}", total_error_calc_count);
    LOG_INFO("HASH: {}", PliBasedFDAlgorithm::Fletcher16());
}

}  // namespace algos
