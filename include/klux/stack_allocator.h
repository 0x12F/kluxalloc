#pragma once

#include "klux/allocator_base.h"
#include "klux/allocator_stats.h"

namespace klux {

class StackAllocator : public AllocatorBase {
public:
    struct Marker {
        size_t offset;
    };

    explicit StackAllocator(size_t size);
    ~StackAllocator() override;

    void* allocate(size_t size, size_t alignment = 8) override;
    void deallocate(void* ptr) override;
    void reset() override;

    Marker getMarker() const;
    void freeToMarker(Marker marker);

    size_t getTotalAllocated() const override { return stats_.getStats().totalAllocated; }
    size_t getPeakUsage() const override { return stats_.getStats().peakUsage; }
    size_t getAllocationCount() const override { return stats_.getStats().allocationCount; }

    size_t getCapacity() const { return capacity_; }
    size_t getUsed() const { return offset_; }

private:
    struct AllocationHeader {
        size_t padding;
    };

    void* memory_;
    size_t capacity_;
    size_t offset_;
    StatsTracker stats_;
};

} // namespace klux

