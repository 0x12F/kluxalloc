#pragma once

#include "klux/allocator_base.h"
#include "klux/allocator_stats.h"
#include <cstdint>

namespace klux {

class BuddyAllocator : public AllocatorBase {
public:
    explicit BuddyAllocator(size_t size);
    ~BuddyAllocator() override;

    void* allocate(size_t size, size_t alignment = 8) override;
    void deallocate(void* ptr) override;
    void reset() override;

    size_t getTotalAllocated() const override { return stats_.getStats().totalAllocated; }
    size_t getPeakUsage() const override { return stats_.getStats().peakUsage; }
    size_t getAllocationCount() const override { return stats_.getStats().allocationCount; }

private:
    static constexpr size_t MIN_BLOCK_SIZE = 64;
    static constexpr size_t MAX_LEVELS = 32;

    struct BlockHeader {
        size_t level;
        bool isFree;
    };

    struct FreeBlock {
        FreeBlock* next;
    };

    size_t getLevelForSize(size_t size) const;
    size_t getBlockSize(size_t level) const;
    void* allocateBlock(size_t level);
    void freeBlock(void* ptr, size_t level);
    void splitBlock(size_t level);
    void* getBuddy(void* block, size_t level) const;

    void* memory_;
    size_t capacity_;
    size_t maxLevel_;
    FreeBlock* freeLists_[MAX_LEVELS];
    StatsTracker stats_;
};

} // namespace klux

