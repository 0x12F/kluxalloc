#pragma once

#include "klux/allocator_base.h"
#include "klux/allocator_stats.h"

namespace klux {

class FreeListAllocator : public AllocatorBase {
public:
    enum class PlacementPolicy {
        FirstFit,
        BestFit
    };

    explicit FreeListAllocator(size_t size, PlacementPolicy policy = PlacementPolicy::FirstFit);
    ~FreeListAllocator() override;

    void* allocate(size_t size, size_t alignment = 8) override;
    void deallocate(void* ptr) override;
    void reset() override;

    size_t getTotalAllocated() const override { return stats_.getStats().totalAllocated; }
    size_t getPeakUsage() const override { return stats_.getStats().peakUsage; }
    size_t getAllocationCount() const override { return stats_.getStats().allocationCount; }

    size_t getCapacity() const { return capacity_; }

private:
    struct AllocationHeader {
        size_t size;
        size_t padding;
    };

    struct FreeBlock {
        size_t size;
        FreeBlock* next;
    };

    void coalesceFreeBlocks();
    void insertFreeBlock(FreeBlock* block);
    FreeBlock* findBestFit(size_t size);
    FreeBlock* findFirstFit(size_t size);

    void* memory_;
    size_t capacity_;
    FreeBlock* freeList_;
    PlacementPolicy policy_;
    StatsTracker stats_;
};

} // namespace klux

