#include "klux/stack_allocator.h"
#include "platform.h"
#include <cstring>

namespace klux {

StackAllocator::StackAllocator(size_t size)
    : memory_(nullptr)
    , capacity_(size)
    , offset_(0) {
    memory_ = platform::allocateVirtualMemory(size);
}

StackAllocator::~StackAllocator() {
    if (memory_) {
        platform::freeVirtualMemory(memory_, capacity_);
    }
}

void* StackAllocator::allocate(size_t size, size_t alignment) {
    if (!memory_ || size == 0) return nullptr;

    uintptr_t current = reinterpret_cast<uintptr_t>(memory_) + offset_;
    uintptr_t aligned = platform::alignForward(current + sizeof(AllocationHeader), alignment);
    size_t padding = aligned - current - sizeof(AllocationHeader);

    size_t totalSize = sizeof(AllocationHeader) + padding + size;
    if (offset_ + totalSize > capacity_) {
        return nullptr;
    }

    AllocationHeader* header = reinterpret_cast<AllocationHeader*>(current);
    header->padding = padding;

    offset_ += totalSize;
    stats_.onAllocate(size);

    return reinterpret_cast<void*>(aligned);
}

void StackAllocator::deallocate(void* ptr) {
    if (!ptr) return;

    uintptr_t current = reinterpret_cast<uintptr_t>(ptr);
    uintptr_t headerAddr = current - sizeof(AllocationHeader);
    AllocationHeader* tempHeader = reinterpret_cast<AllocationHeader*>(headerAddr);
    AllocationHeader* header = reinterpret_cast<AllocationHeader*>(headerAddr - tempHeader->padding);

    size_t newOffset = reinterpret_cast<uintptr_t>(header) - reinterpret_cast<uintptr_t>(memory_);
    
    if (newOffset < offset_) {
        size_t freed = offset_ - newOffset;
        offset_ = newOffset;
        stats_.onDeallocate(freed);
    }
}

void StackAllocator::reset() {
    offset_ = 0;
    stats_.onReset();
}

StackAllocator::Marker StackAllocator::getMarker() const {
    return Marker{offset_};
}

void StackAllocator::freeToMarker(Marker marker) {
    if (marker.offset <= offset_) {
        size_t freed = offset_ - marker.offset;
        offset_ = marker.offset;
        if (freed > 0) {
            stats_.onDeallocate(freed);
        }
    }
}

} // namespace klux

