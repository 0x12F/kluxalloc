#include "klux/freelist_allocator.h"
#include "platform.h"
#include <cstring>
#include <algorithm>

namespace klux {

FreeListAllocator::FreeListAllocator(size_t size, PlacementPolicy policy)
    : memory_(nullptr)
    , capacity_(size)
    , freeList_(nullptr)
    , policy_(policy) {
    
    memory_ = platform::allocateVirtualMemory(size);
    if (memory_) {
        reset();
    }
}

FreeListAllocator::~FreeListAllocator() {
    if (memory_) {
        platform::freeVirtualMemory(memory_, capacity_);
    }
}

void* FreeListAllocator::allocate(size_t size, size_t alignment) {
    if (!memory_ || size == 0) return nullptr;

    FreeBlock* block = (policy_ == PlacementPolicy::BestFit) 
        ? findBestFit(size + sizeof(AllocationHeader) + alignment)
        : findFirstFit(size + sizeof(AllocationHeader) + alignment);

    if (!block) return nullptr;

    uintptr_t blockAddr = reinterpret_cast<uintptr_t>(block);
    uintptr_t aligned = platform::alignForward(blockAddr + sizeof(AllocationHeader), alignment);
    size_t padding = aligned - blockAddr - sizeof(AllocationHeader);

    size_t requiredSize = sizeof(AllocationHeader) + padding + size;

    if (block->size > requiredSize + sizeof(FreeBlock)) {
        FreeBlock* newBlock = reinterpret_cast<FreeBlock*>(blockAddr + requiredSize);
        newBlock->size = block->size - requiredSize;
        newBlock->next = block->next;
        
        FreeBlock** current = &freeList_;
        while (*current && *current != block) {
            current = &(*current)->next;
        }
        if (*current == block) {
            *current = newBlock;
        }
    } else {
        FreeBlock** current = &freeList_;
        while (*current && *current != block) {
            current = &(*current)->next;
        }
        if (*current == block) {
            *current = block->next;
        }
    }

    AllocationHeader* header = reinterpret_cast<AllocationHeader*>(blockAddr);
    header->size = size;
    header->padding = padding;

    stats_.onAllocate(size);
    return reinterpret_cast<void*>(aligned);
}

void FreeListAllocator::deallocate(void* ptr) {
    if (!ptr || !memory_) return;

    uintptr_t userAddr = reinterpret_cast<uintptr_t>(ptr);
    AllocationHeader* header = reinterpret_cast<AllocationHeader*>(userAddr - sizeof(AllocationHeader) - reinterpret_cast<AllocationHeader*>(userAddr - sizeof(AllocationHeader))->padding);
    
    uintptr_t blockAddr = reinterpret_cast<uintptr_t>(header);
    size_t blockSize = sizeof(AllocationHeader) + header->padding + header->size;

    FreeBlock* block = reinterpret_cast<FreeBlock*>(blockAddr);
    block->size = blockSize;
    
    insertFreeBlock(block);
    coalesceFreeBlocks();

    stats_.onDeallocate(header->size);
}

void FreeListAllocator::reset() {
    freeList_ = static_cast<FreeBlock*>(memory_);
    freeList_->size = capacity_;
    freeList_->next = nullptr;
    stats_.onReset();
}

void FreeListAllocator::insertFreeBlock(FreeBlock* block) {
    if (!freeList_ || reinterpret_cast<uintptr_t>(block) < reinterpret_cast<uintptr_t>(freeList_)) {
        block->next = freeList_;
        freeList_ = block;
        return;
    }

    FreeBlock* current = freeList_;
    while (current->next && reinterpret_cast<uintptr_t>(current->next) < reinterpret_cast<uintptr_t>(block)) {
        current = current->next;
    }

    block->next = current->next;
    current->next = block;
}

void FreeListAllocator::coalesceFreeBlocks() {
    FreeBlock* current = freeList_;
    
    while (current && current->next) {
        uintptr_t currentEnd = reinterpret_cast<uintptr_t>(current) + current->size;
        uintptr_t nextStart = reinterpret_cast<uintptr_t>(current->next);

        if (currentEnd == nextStart) {
            current->size += current->next->size;
            current->next = current->next->next;
        } else {
            current = current->next;
        }
    }
}

FreeListAllocator::FreeBlock* FreeListAllocator::findBestFit(size_t size) {
    FreeBlock* bestFit = nullptr;
    FreeBlock* current = freeList_;

    while (current) {
        if (current->size >= size) {
            if (!bestFit || current->size < bestFit->size) {
                bestFit = current;
            }
        }
        current = current->next;
    }

    return bestFit;
}

FreeListAllocator::FreeBlock* FreeListAllocator::findFirstFit(size_t size) {
    FreeBlock* current = freeList_;

    while (current) {
        if (current->size >= size) {
            return current;
        }
        current = current->next;
    }

    return nullptr;
}

} // namespace klux

