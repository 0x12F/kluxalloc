#pragma once

#include "klux/allocator_base.h"
#include "klux/allocator_stats.h"
#include <vector>

namespace klux {

class ArenaAllocator : public AllocatorBase {
public:
    explicit ArenaAllocator(size_t chunkSize = 65536);
    ~ArenaAllocator() override;

    void* allocate(size_t size, size_t alignment = 8) override;
    void deallocate(void* ptr) override;
    void reset() override;

    size_t getTotalAllocated() const override { return stats_.getStats().totalAllocated; }
    size_t getPeakUsage() const override { return stats_.getStats().peakUsage; }
    size_t getAllocationCount() const override { return stats_.getStats().allocationCount; }

    size_t getChunkCount() const { return chunks_.size(); }
    size_t getTotalCapacity() const;

private:
    struct Chunk {
        void* memory;
        size_t size;
        size_t offset;
    };

    bool allocateNewChunk(size_t minSize);

    std::vector<Chunk> chunks_;
    size_t defaultChunkSize_;
    StatsTracker stats_;
};

} // namespace klux

