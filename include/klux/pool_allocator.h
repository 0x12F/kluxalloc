#pragma once

#include "klux/allocator_base.h"
#include "klux/allocator_stats.h"

namespace klux {

class PoolAllocator : public AllocatorBase {
public:
    PoolAllocator(size_t blockSize, size_t blockCount);
    ~PoolAllocator() override;

    void* allocate(size_t size, size_t alignment = 8) override;
    void deallocate(void* ptr) override;
    void reset() override;

    size_t getTotalAllocated() const override { return stats_.getStats().totalAllocated; }
    size_t getPeakUsage() const override { return stats_.getStats().peakUsage; }
    size_t getAllocationCount() const override { return stats_.getStats().allocationCount; }

    size_t getBlockSize() const { return blockSize_; }
    size_t getBlockCount() const { return blockCount_; }
    size_t getFreeBlockCount() const;

private:
    struct FreeBlock {
        FreeBlock* next;
    };

    void* memory_;
    size_t blockSize_;
    size_t blockCount_;
    FreeBlock* freeList_;
    StatsTracker stats_;
};

} // namespace klux

