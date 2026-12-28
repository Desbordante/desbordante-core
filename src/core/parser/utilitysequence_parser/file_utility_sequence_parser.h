#pragma once

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <string>

#include "core/model/utility_sequence/iutilitysequence_stream.h"

namespace parser {

class FileUtilitySequenceParser : public model::IUtilitySequenceStream {
public:
    explicit FileUtilitySequenceParser(std::filesystem::path);
    bool HasNext() override;
    model::TimedUtilityEventSet GetNext() override;

private:
    std::filesystem::path path_;
    std::ifstream file_;
    std::string current_line_;
    bool has_buffered_line_ = false;
    size_t current_line_number_ = 0;

    bool PeekNextLine();
};
}  // namespace parser