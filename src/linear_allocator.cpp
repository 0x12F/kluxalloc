#include "klux/linear_allocator.h"
#include "platform.h"

namespace klux {

LinearAllocator::LinearAllocator(size_t size)
    : memory_(nullptr)
    , capacity_(size)
    , offset_(0) {
    memory_ = platform::allocateVirtualMemory(size);
}

LinearAllocator::~LinearAllocator() {
    if (memory_) {
        platform::freeVirtualMemory(memory_, capacity_);
    }
}

void* LinearAllocator::allocate(size_t size, size_t alignment) {
    if (!memory_ || size == 0) return nullptr;

    uintptr_t current = reinterpret_cast<uintptr_t>(memory_) + offset_;
    uintptr_t aligned = platform::alignForward(current, alignment);
    size_t padding = aligned - current;

    if (offset_ + padding + size > capacity_) {
        return nullptr;
    }

    offset_ += padding + size;
    stats_.onAllocate(size);

    return reinterpret_cast<void*>(aligned);
}

void LinearAllocator::deallocate(void* ptr) {
    (void)ptr;
}

void LinearAllocator::reset() {
    offset_ = 0;
    stats_.onReset();
}

} // namespace klux

