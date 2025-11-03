#pragma once

#include "klux/allocator_base.h"
#include "klux/allocator_stats.h"
#include <vector>

namespace klux {

class SlabAllocator : public AllocatorBase {
public:
    struct SlabConfig {
        size_t objectSize;
        size_t objectsPerSlab;
    };

    explicit SlabAllocator(const std::vector<SlabConfig>& configs);
    ~SlabAllocator() override;

    void* allocate(size_t size, size_t alignment = 8) override;
    void deallocate(void* ptr) override;
    void reset() override;

    size_t getTotalAllocated() const override { return stats_.getStats().totalAllocated; }
    size_t getPeakUsage() const override { return stats_.getStats().peakUsage; }
    size_t getAllocationCount() const override { return stats_.getStats().allocationCount; }

private:
    struct FreeObject {
        FreeObject* next;
    };

    struct Slab {
        void* memory;
        size_t objectSize;
        size_t objectCount;
        FreeObject* freeList;
        Slab* next;
    };

    struct SlabCache {
        size_t objectSize;
        size_t objectsPerSlab;
        Slab* slabs;
    };

    Slab* allocateSlab(SlabCache& cache);
    SlabCache* findCache(size_t size);

    std::vector<SlabCache> caches_;
    StatsTracker stats_;
};

} // namespace klux

