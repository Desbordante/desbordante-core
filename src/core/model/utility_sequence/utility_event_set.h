#pragma once

#include <utility>
#include <vector>

#include "core/model/sequence/timestamp.h"
#include "core/model/utility_sequence/utility_event.h"

namespace model {

class UtilityEventSet {
    std::vector<UtilityEvent> events_;
    Utility total_utility_ = 0;

public:
    UtilityEventSet() {}

    UtilityEventSet(std::vector<UtilityEvent> events, Utility total_utility)
        : events_(std::move(events)), total_utility_(total_utility) {}

    std::vector<UtilityEvent> const& GetUtilityEvents() const {
        return events_;
    }

    Utility GetTotalUtility() const {
        return total_utility_;
    }
};

class TimedUtilityEventSet : public UtilityEventSet {
private:
    Timestamp timestamp_;

public:
    TimedUtilityEventSet(std::vector<UtilityEvent> events, Utility total_utility,
                         Timestamp timestamp)
        : UtilityEventSet(std::move(events), total_utility), timestamp_(timestamp) {}

    Timestamp GetTimestamp() const {
        return timestamp_;
    }
};

}  // namespace model