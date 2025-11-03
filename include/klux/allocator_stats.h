#pragma once

#include <cstddef>
#include <cstdint>

namespace klux {

struct AllocationStats {
    size_t totalAllocated = 0;
    size_t peakUsage = 0;
    size_t currentUsage = 0;
    size_t allocationCount = 0;
    size_t deallocationCount = 0;
    size_t resetCount = 0;

    void recordAllocation(size_t size);
    void recordDeallocation(size_t size);
    void recordReset();
    double getFragmentationRatio() const;
};

class StatsTracker {
public:
    StatsTracker();
    ~StatsTracker();

    void onAllocate(size_t size);
    void onDeallocate(size_t size);
    void onReset();

    const AllocationStats& getStats() const { return stats_; }
    void reset();

    void exportToCSV(const char* filename) const;

private:
    AllocationStats stats_;
};

} // namespace klux

