#pragma once

#include "core/model/utility_sequence/utility_event_set.h"
#include "core/util/export.h"

namespace model {
class DESBORDANTE_EXPORT IUtilitySequenceStream {
public:
    virtual ~IUtilitySequenceStream() = default;

    virtual bool HasNext() = 0;

    virtual TimedUtilityEventSet GetNext() = 0;
};
}  // namespace model