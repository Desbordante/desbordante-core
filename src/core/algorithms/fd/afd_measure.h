#pragma once

#include "core/util/export.h"

namespace algos {

// Shared measure selection for the calculator, TANE, and FDVerifier.
// Calculation methods return either the AFD measure or its error (1 - measure).
enum class DESBORDANTE_EXPORT AfdMeasure : char {
    kG1 = 0,
    kPdep,
    kTau,
    kMuPlus,
    kRho,
    kFi,
    kG2,
    kG3,
    kG1S,
    kRfiPlus,
    kRfiPrimePlus,
    kSfi,
    kG1Prime,
    kG3Prime
};

// Preserve the old type name for existing C++ callers.
using AfdErrorMeasure = AfdMeasure;

}  // namespace algos
