#pragma once

#include <magic_enum/magic_enum.hpp>

#include "core/algorithms/fd/aidfd/aid.h"
#include "core/algorithms/fd/eulerfd/eulerfd.h"
#include "core/algorithms/fd/hyfd/hyfd.h"
#include "core/algorithms/fd/pyro/pyro.h"
#include "core/algorithms/fd/tane/tane.h"
#include "core/config/max_lhs/type.h"
#include "core/config/names.h"
#include "core/config/thread_number/type.h"
#include "tests/benchmark/benchmark_comparer.h"
#include "tests/benchmark/benchmark_runner.h"
#include "tests/common/all_csv_configs.h"

namespace benchmark {

inline void FDBenchmark(BenchmarkRunner& runner, BenchmarkComparer& comparer) {
    using namespace config::names;

    // HyFD became less "stable" after merging #580, so for now threshold is 70%
    auto hyfd_name = runner.RegisterSimpleBenchmark<algos::hyfd::HyFD>(
            tests::kIowa650k,
            {{kThreads, static_cast<config::ThreadNumType>(1)},
             {kMaximumLhs, static_cast<config::MaxLhsType>(2)}},
            "");
    comparer.SetThreshold(hyfd_name, 75);

    auto pyro_name = runner.RegisterSimpleBenchmark<algos::Pyro>(
            tests::kIowa550k,
            {{kError, static_cast<config::ErrorType>(0.0)},
             {kSeed, static_cast<decltype(algos::pyro::Parameters::seed)>(0)},
             {kMaximumLhs, static_cast<config::MaxLhsType>(2)},
             {kThreads, static_cast<config::ThreadNumType>(1)}},
            "");
    comparer.SetThreshold(pyro_name, 22);

    for (auto measure : magic_enum::enum_values<algos::AfdErrorMeasure>()) {
        switch (measure) {
            // These measures require more memory than GitHub-hosted runners have
            // TODO(#836): Investigate Tane memory consumption and enable these benchmarks
            case algos::AfdErrorMeasure::kRho:
            case algos::AfdErrorMeasure::kFi:
            case algos::AfdErrorMeasure::kG2:
            case algos::AfdErrorMeasure::kG3:
            case algos::AfdErrorMeasure::kG3Prime:
            case algos::AfdErrorMeasure::kG1S:
            // Skip RFI+, RFI'+, and SFI because their calculations are too slow
            // for these TANE benchmarks.
            case algos::AfdErrorMeasure::kRfiPlus:
            case algos::AfdErrorMeasure::kRfiPrimePlus:
            case algos::AfdErrorMeasure::kSfi:
                continue;
            default:
                break;
        }

        // mu_plus is much slower than other measures
        auto dataset = measure == algos::AfdErrorMeasure::kMuPlus ? tests::kMushroomPlus2attr1500
                                                                  : tests::kMushroomPlus3attr1300;
        auto tane_name = runner.RegisterSimpleBenchmark<algos::Tane>(
                dataset,
                {{kError, static_cast<config::ErrorType>(0.95)}, {kAfdErrorMeasure, measure}},
                std::string(magic_enum::enum_name(measure)));
        comparer.SetThreshold(tane_name, 20);
    }

// EulerFD tests are currently disabled, since test below runs less than a second, and
// for reasonable run times we need EulerFD options, which are not implemented yet
#if 0
    auto eulerfd_name = testing.RegisterSimpleTest<algos::EulerFD>(
            tests::kBreastCancer, {{kCustomRandom, std::optional<int>{47}}}, "", 20);
    comparer.SetThreshold(eulerfd_name, 20);
#endif

    auto aid_name = runner.RegisterSimpleBenchmark<algos::Aid>(tests::kIowa1kk, {}, "");
    comparer.SetThreshold(aid_name, 40);
}

}  // namespace benchmark
