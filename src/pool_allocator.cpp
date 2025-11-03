#include "klux/pool_allocator.h"
#include "platform.h"
#include <algorithm>

namespace klux {

PoolAllocator::PoolAllocator(size_t blockSize, size_t blockCount)
    : memory_(nullptr)
    , blockSize_(std::max(blockSize, sizeof(FreeBlock)))
    , blockCount_(blockCount)
    , freeList_(nullptr) {
    
    size_t totalSize = blockSize_ * blockCount_;
    memory_ = platform::allocateVirtualMemory(totalSize);

    if (memory_) {
        reset();
    }
}

PoolAllocator::~PoolAllocator() {
    if (memory_) {
        platform::freeVirtualMemory(memory_, blockSize_ * blockCount_);
    }
}

void* PoolAllocator::allocate(size_t size, size_t alignment) {
    (void)alignment;
    
    if (!memory_ || size > blockSize_ || !freeList_) {
        return nullptr;
    }

    FreeBlock* block = freeList_;
    freeList_ = block->next;

    stats_.onAllocate(blockSize_);
    return block;
}

void PoolAllocator::deallocate(void* ptr) {
    if (!ptr || !memory_) return;

    uintptr_t start = reinterpret_cast<uintptr_t>(memory_);
    uintptr_t end = start + (blockSize_ * blockCount_);
    uintptr_t ptrAddr = reinterpret_cast<uintptr_t>(ptr);

    if (ptrAddr < start || ptrAddr >= end) {
        return;
    }

    FreeBlock* block = static_cast<FreeBlock*>(ptr);
    block->next = freeList_;
    freeList_ = block;

    stats_.onDeallocate(blockSize_);
}

void PoolAllocator::reset() {
    freeList_ = nullptr;
    
    for (size_t i = 0; i < blockCount_; ++i) {
        uintptr_t addr = reinterpret_cast<uintptr_t>(memory_) + (i * blockSize_);
        FreeBlock* block = reinterpret_cast<FreeBlock*>(addr);
        block->next = freeList_;
        freeList_ = block;
    }

    stats_.onReset();
}

size_t PoolAllocator::getFreeBlockCount() const {
    size_t count = 0;
    FreeBlock* current = freeList_;
    while (current) {
        ++count;
        current = current->next;
    }
    return count;
}

} // namespace klux

