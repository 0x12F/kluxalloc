#include "klux/slab_allocator.h"
#include "platform.h"
#include <algorithm>

namespace klux {

SlabAllocator::SlabAllocator(const std::vector<SlabConfig>& configs) {
    for (const auto& config : configs) {
        SlabCache cache;
        cache.objectSize = std::max(config.objectSize, sizeof(FreeObject));
        cache.objectsPerSlab = config.objectsPerSlab;
        cache.slabs = nullptr;
        caches_.push_back(cache);
    }

    std::sort(caches_.begin(), caches_.end(),
        [](const SlabCache& a, const SlabCache& b) {
            return a.objectSize < b.objectSize;
        });
}

SlabAllocator::~SlabAllocator() {
    for (auto& cache : caches_) {
        Slab* slab = cache.slabs;
        while (slab) {
            Slab* next = slab->next;
            if (slab->memory) {
                platform::freeVirtualMemory(slab->memory, 
                    slab->objectSize * slab->objectCount);
            }
            delete slab;
            slab = next;
        }
    }
}

void* SlabAllocator::allocate(size_t size, size_t alignment) {
    (void)alignment;
    
    if (size == 0) return nullptr;

    SlabCache* cache = findCache(size);
    if (!cache) return nullptr;

    Slab* slab = cache->slabs;
    while (slab) {
        if (slab->freeList) {
            FreeObject* obj = slab->freeList;
            slab->freeList = obj->next;
            stats_.onAllocate(cache->objectSize);
            return obj;
        }
        slab = slab->next;
    }

    slab = allocateSlab(*cache);
    if (!slab || !slab->freeList) return nullptr;

    FreeObject* obj = slab->freeList;
    slab->freeList = obj->next;
    stats_.onAllocate(cache->objectSize);
    return obj;
}

void SlabAllocator::deallocate(void* ptr) {
    if (!ptr) return;

    for (auto& cache : caches_) {
        Slab* slab = cache.slabs;
        while (slab) {
            uintptr_t slabStart = reinterpret_cast<uintptr_t>(slab->memory);
            uintptr_t slabEnd = slabStart + (slab->objectSize * slab->objectCount);
            uintptr_t ptrAddr = reinterpret_cast<uintptr_t>(ptr);

            if (ptrAddr >= slabStart && ptrAddr < slabEnd) {
                FreeObject* obj = static_cast<FreeObject*>(ptr);
                obj->next = slab->freeList;
                slab->freeList = obj;
                stats_.onDeallocate(cache.objectSize);
                return;
            }
            slab = slab->next;
        }
    }
}

void SlabAllocator::reset() {
    for (auto& cache : caches_) {
        Slab* slab = cache.slabs;
        while (slab) {
            slab->freeList = nullptr;
            for (size_t i = 0; i < slab->objectCount; ++i) {
                uintptr_t objAddr = reinterpret_cast<uintptr_t>(slab->memory) + 
                    (i * slab->objectSize);
                FreeObject* obj = reinterpret_cast<FreeObject*>(objAddr);
                obj->next = slab->freeList;
                slab->freeList = obj;
            }
            slab = slab->next;
        }
    }
    stats_.onReset();
}

SlabAllocator::Slab* SlabAllocator::allocateSlab(SlabCache& cache) {
    size_t totalSize = cache.objectSize * cache.objectsPerSlab;
    void* memory = platform::allocateVirtualMemory(totalSize);
    if (!memory) return nullptr;

    Slab* slab = new Slab;
    slab->memory = memory;
    slab->objectSize = cache.objectSize;
    slab->objectCount = cache.objectsPerSlab;
    slab->freeList = nullptr;
    slab->next = cache.slabs;
    cache.slabs = slab;

    for (size_t i = 0; i < cache.objectsPerSlab; ++i) {
        uintptr_t objAddr = reinterpret_cast<uintptr_t>(memory) + (i * cache.objectSize);
        FreeObject* obj = reinterpret_cast<FreeObject*>(objAddr);
        obj->next = slab->freeList;
        slab->freeList = obj;
    }

    return slab;
}

SlabAllocator::SlabCache* SlabAllocator::findCache(size_t size) {
    for (auto& cache : caches_) {
        if (cache.objectSize >= size) {
            return &cache;
        }
    }
    return nullptr;
}

} // namespace klux

