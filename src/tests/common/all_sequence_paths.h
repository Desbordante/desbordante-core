#pragma once

#include <filesystem>

namespace tests {

extern std::filesystem::path const kMaxFemBaselinePath;
extern std::filesystem::path const kMaxFemWindowPath;
extern std::filesystem::path const kMaxFemParallelPath;
extern std::filesystem::path const kMaxFemPruningPath;

extern std::filesystem::path const kHuespanBaselinePath;
extern std::filesystem::path const kHuespanInvalidSequencePath;
extern std::filesystem::path const kHuespanInvalidUtilitiesPath;
extern std::filesystem::path const kHuespanInvalidTotalUtilityPath;

}  // namespace tests
