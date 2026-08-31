#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "core/model/types/builtin.h"

namespace algos::sd::util {

[[nodiscard]] inline long double HalfUlp(double value) {
    double const magnitude = std::abs(value);
    double const direction = magnitude == std::numeric_limits<double>::max()
                                     ? 0.0
                                     : std::numeric_limits<double>::infinity();
    return std::abs(static_cast<long double>(std::nextafter(magnitude, direction)) - magnitude) /
           2.0L;
}

[[nodiscard]] inline long double ComparisonTolerance(long double lhs, long double rhs) {
    long double constexpr factor =
            static_cast<long double>(std::numeric_limits<double>::epsilon()) * 100.0L;
    return factor * std::max({1.0L, std::abs(lhs), std::abs(rhs)});
}

[[nodiscard]] inline double ParseNumeric(std::string const& raw) {
    size_t parsed = 0;
    double value = 0.0;
    try {
        value = std::stod(raw, &parsed);
    } catch (std::exception const&) {
        throw std::runtime_error("Failed to parse numeric value.");
    }
    for (size_t i = parsed; i < raw.size(); ++i) {
        if (!std::isspace(static_cast<unsigned char>(raw[i]))) {
            throw std::runtime_error("Failed to parse numeric value.");
        }
    }
    if (!std::isfinite(value)) {
        throw std::runtime_error("Numeric values must be finite.");
    }
    return value;
}

[[nodiscard]] inline std::optional<std::pair<double, double>> ParseNumericPair(
        std::vector<std::string> const& row, size_t row_index, size_t lhs, size_t rhs) {
    auto is_missing = [](std::string const& cell) {
        return cell == model::Null::kValue ||
               std::all_of(cell.begin(), cell.end(),
                           [](unsigned char c) { return std::isspace(c); });
    };
    if (row.size() <= std::max(lhs, rhs) || is_missing(row[lhs]) || is_missing(row[rhs])) {
        return std::nullopt;
    }

    auto parse = [&](size_t column) {
        try {
            return ParseNumeric(row[column]);
        } catch (std::runtime_error const& e) {
            throw std::runtime_error(std::string(e.what()) + " Input row " +
                                     std::to_string(row_index) + ", column " +
                                     std::to_string(column) + " (zero-based).");
        }
    };
    return std::pair{parse(lhs), parse(rhs)};
}

}  // namespace algos::sd::util
