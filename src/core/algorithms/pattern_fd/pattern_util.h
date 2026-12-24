#pragma once

#include <stdexcept>
#include <string>
#include <string_view>

namespace algos::pattern_fd {

[[noreturn]] inline void InvalidPattern(std::string_view reason) {
    throw std::invalid_argument("Invalid Pattern FD pattern: " + std::string(reason));
}

}  // namespace algos::pattern_fd
