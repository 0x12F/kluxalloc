#pragma once

#include "klux/allocator_base.h"
#include "klux/allocator_stats.h"

namespace klux {

class LinearAllocator : public AllocatorBase {
public:
    explicit LinearAllocator(size_t size);
    ~LinearAllocator() override;

    void* allocate(size_t size, size_t alignment = 8) override;
    void deallocate(void* ptr) override;
    void reset() override;

    size_t getTotalAllocated() const override { return stats_.getStats().totalAllocated; }
    size_t getPeakUsage() const override { return stats_.getStats().peakUsage; }
    size_t getAllocationCount() const override { return stats_.getStats().allocationCount; }

    size_t getCapacity() const { return capacity_; }
    size_t getUsed() const { return offset_; }

private:
    void* memory_;
    size_t capacity_;
    size_t offset_;
    StatsTracker stats_;
};

} // namespace klux

