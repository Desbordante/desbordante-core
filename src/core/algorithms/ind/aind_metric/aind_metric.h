#pragma once

#include "core/util/export.h"

namespace algos {

enum class DESBORDANTE_EXPORT AINDMeasure : char {
    kG3Prime = 0,  // Duplicate-unaware metric (G3').
    kG3,           // Duplicate-aware metric (G3).
};
}  // namespace algos
