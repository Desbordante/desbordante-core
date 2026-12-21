#pragma once

#include <cstdint>
#include <utility>

#include "core/model/sequence/event.h"

namespace model {
using Utility = uint64_t;
using UtilityEvent = std::pair<Event, Utility>;

}  // namespace model