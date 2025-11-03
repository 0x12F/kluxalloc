#include "klux/buddy_allocator.h"
#include "platform.h"
#include <cmath>
#include <algorithm>

namespace klux {

BuddyAllocator::BuddyAllocator(size_t size)
    : memory_(nullptr)
    , capacity_(size)
    , maxLevel_(0) {
    
    for (size_t i = 0; i < MAX_LEVELS; ++i) {
        freeLists_[i] = nullptr;
    }

    while ((MIN_BLOCK_SIZE << maxLevel_) < size) {
        maxLevel_++;
    }
    capacity_ = MIN_BLOCK_SIZE << maxLevel_;

    memory_ = platform::allocateVirtualMemory(capacity_);
    if (memory_) {
        reset();
    }
}

BuddyAllocator::~BuddyAllocator() {
    if (memory_) {
        platform::freeVirtualMemory(memory_, capacity_);
    }
}

void* BuddyAllocator::allocate(size_t size, size_t alignment) {
    if (!memory_ || size == 0) return nullptr;

    size_t requiredSize = size + sizeof(BlockHeader) + alignment;
    size_t level = getLevelForSize(requiredSize);

    if (level > maxLevel_) return nullptr;

    void* block = allocateBlock(level);
    if (!block) return nullptr;

    BlockHeader* header = static_cast<BlockHeader*>(block);
    header->level = level;
    header->isFree = false;

    uintptr_t userAddr = reinterpret_cast<uintptr_t>(block) + sizeof(BlockHeader);
    uintptr_t aligned = platform::alignForward(userAddr, alignment);

    stats_.onAllocate(size);
    return reinterpret_cast<void*>(aligned);
}

void BuddyAllocator::deallocate(void* ptr) {
    if (!ptr || !memory_) return;

    uintptr_t userAddr = reinterpret_cast<uintptr_t>(ptr);
    BlockHeader* header = reinterpret_cast<BlockHeader*>(userAddr - sizeof(BlockHeader));

    if (header->isFree) return;

    size_t level = header->level;
    freeBlock(header, level);

    stats_.onDeallocate(getBlockSize(level) - sizeof(BlockHeader));
}

void BuddyAllocator::reset() {
    for (size_t i = 0; i < MAX_LEVELS; ++i) {
        freeLists_[i] = nullptr;
    }

    freeLists_[maxLevel_] = static_cast<FreeBlock*>(memory_);
    freeLists_[maxLevel_]->next = nullptr;

    stats_.onReset();
}

size_t BuddyAllocator::getLevelForSize(size_t size) const {
    size_t level = 0;
    while ((MIN_BLOCK_SIZE << level) < size && level < maxLevel_) {
        level++;
    }
    return level;
}

size_t BuddyAllocator::getBlockSize(size_t level) const {
    return MIN_BLOCK_SIZE << level;
}

void* BuddyAllocator::allocateBlock(size_t level) {
    if (level > maxLevel_) return nullptr;

    if (freeLists_[level]) {
        FreeBlock* block = freeLists_[level];
        freeLists_[level] = block->next;
        return block;
    }

    if (level == maxLevel_) return nullptr;

    void* largerBlock = allocateBlock(level + 1);
    if (!largerBlock) return nullptr;

    splitBlock(level + 1);
    return allocateBlock(level);
}

void BuddyAllocator::freeBlock(void* ptr, size_t level) {
    BlockHeader* header = static_cast<BlockHeader*>(ptr);
    header->isFree = true;

    void* buddy = getBuddy(ptr, level);
    
    if (buddy && level < maxLevel_) {
        uintptr_t buddyAddr = reinterpret_cast<uintptr_t>(buddy);
        uintptr_t memStart = reinterpret_cast<uintptr_t>(memory_);
        uintptr_t memEnd = memStart + capacity_;

        if (buddyAddr >= memStart && buddyAddr < memEnd) {
            BlockHeader* buddyHeader = static_cast<BlockHeader*>(buddy);
            if (buddyHeader->isFree && buddyHeader->level == level) {
                FreeBlock** current = &freeLists_[level];
                while (*current) {
                    if (*current == static_cast<FreeBlock*>(buddy)) {
                        *current = (*current)->next;
                        break;
                    }
                    current = &(*current)->next;
                }

                void* mergedBlock = (ptr < buddy) ? ptr : buddy;
                freeBlock(mergedBlock, level + 1);
                return;
            }
        }
    }

    FreeBlock* freeBlock = static_cast<FreeBlock*>(ptr);
    freeBlock->next = freeLists_[level];
    freeLists_[level] = freeBlock;
}

void BuddyAllocator::splitBlock(size_t level) {
    if (level == 0 || !freeLists_[level]) return;

    FreeBlock* block = freeLists_[level];
    freeLists_[level] = block->next;

    size_t halfSize = getBlockSize(level - 1);
    
    FreeBlock* firstHalf = block;
    FreeBlock* secondHalf = reinterpret_cast<FreeBlock*>(
        reinterpret_cast<uintptr_t>(block) + halfSize);

    firstHalf->next = freeLists_[level - 1];
    freeLists_[level - 1] = firstHalf;

    secondHalf->next = freeLists_[level - 1];
    freeLists_[level - 1] = secondHalf;
}

void* BuddyAllocator::getBuddy(void* block, size_t level) const {
    uintptr_t blockAddr = reinterpret_cast<uintptr_t>(block);
    uintptr_t memStart = reinterpret_cast<uintptr_t>(memory_);
    size_t blockSize = getBlockSize(level);
    
    uintptr_t offset = blockAddr - memStart;
    uintptr_t buddyOffset = offset ^ blockSize;
    
    return reinterpret_cast<void*>(memStart + buddyOffset);
}

} // namespace klux

