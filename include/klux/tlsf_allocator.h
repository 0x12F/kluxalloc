#pragma once

#include "klux/allocator_base.h"
#include "klux/allocator_stats.h"

namespace klux {

class TLSFAllocator : public AllocatorBase {
public:
    explicit TLSFAllocator(size_t size);
    ~TLSFAllocator() override;

    void* allocate(size_t size, size_t alignment = 8) override;
    void deallocate(void* ptr) override;
    void reset() override;

    size_t getTotalAllocated() const override { return stats_.getStats().totalAllocated; }
    size_t getPeakUsage() const override { return stats_.getStats().peakUsage; }
    size_t getAllocationCount() const override { return stats_.getStats().allocationCount; }

private:
    static constexpr size_t FL_INDEX_MAX = 32;
    static constexpr size_t SL_INDEX_COUNT = 16;
    static constexpr size_t ALIGN_SIZE = 8;
    static constexpr size_t SMALL_BLOCK_SIZE = 256;

    struct BlockHeader {
        BlockHeader* prev_phys;
        size_t size;
        BlockHeader* next_free;
        BlockHeader* prev_free;
    };

    static constexpr size_t BLOCK_HEADER_FREE_BIT = 1 << 0;
    static constexpr size_t BLOCK_HEADER_PREV_FREE_BIT = 1 << 1;
    static constexpr size_t BLOCK_SIZE_MASK = ~(BLOCK_HEADER_FREE_BIT | BLOCK_HEADER_PREV_FREE_BIT);

    void mappingInsert(size_t size, int* fl, int* sl);
    void mappingSearch(size_t size, int* fl, int* sl);
    BlockHeader* searchSuitableBlock(int* fl, int* sl);
    void removeBlock(BlockHeader* block);
    void insertBlock(BlockHeader* block);
    BlockHeader* splitBlock(BlockHeader* block, size_t size);
    BlockHeader* mergeWithPrev(BlockHeader* block);
    BlockHeader* mergeWithNext(BlockHeader* block);

    static size_t blockGetSize(const BlockHeader* block);
    static void blockSetSize(BlockHeader* block, size_t size);
    static bool blockIsFree(const BlockHeader* block);
    static void blockSetFree(BlockHeader* block);
    static void blockSetUsed(BlockHeader* block);
    static bool blockIsPrevFree(const BlockHeader* block);
    static void blockSetPrevFree(BlockHeader* block);
    static void blockSetPrevUsed(BlockHeader* block);

    void* memory_;
    size_t capacity_;
    BlockHeader* blocks_[FL_INDEX_MAX][SL_INDEX_COUNT];
    uint32_t flBitmap_;
    uint32_t slBitmap_[FL_INDEX_MAX];
    StatsTracker stats_;
};

} // namespace klux

