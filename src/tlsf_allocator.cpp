#include "klux/tlsf_allocator.h"
#include "platform.h"
#include <cstring>

namespace klux {

static inline int fls(uint32_t word) {
    if (word == 0) return -1;
    int bit = 31;
    if (!(word & 0xffff0000)) { word <<= 16; bit -= 16; }
    if (!(word & 0xff000000)) { word <<= 8; bit -= 8; }
    if (!(word & 0xf0000000)) { word <<= 4; bit -= 4; }
    if (!(word & 0xc0000000)) { word <<= 2; bit -= 2; }
    if (!(word & 0x80000000)) { bit -= 1; }
    return bit;
}

static inline int ffs(uint32_t word) {
    return fls(word & (~word + 1));
}

TLSFAllocator::TLSFAllocator(size_t size)
    : memory_(nullptr)
    , capacity_(size)
    , flBitmap_(0) {
    
    std::memset(blocks_, 0, sizeof(blocks_));
    std::memset(slBitmap_, 0, sizeof(slBitmap_));

    memory_ = platform::allocateVirtualMemory(size);
    if (memory_) {
        reset();
    }
}

TLSFAllocator::~TLSFAllocator() {
    if (memory_) {
        platform::freeVirtualMemory(memory_, capacity_);
    }
}

void* TLSFAllocator::allocate(size_t size, size_t alignment) {
    (void)alignment;
    
    if (!memory_ || size == 0) return nullptr;

    size_t adjustedSize = platform::alignSize(size + sizeof(BlockHeader), ALIGN_SIZE);
    
    int fl, sl;
    mappingSearch(adjustedSize, &fl, &sl);
    
    BlockHeader* block = searchSuitableBlock(&fl, &sl);
    if (!block) return nullptr;

    removeBlock(block);
    
    size_t blockSize = blockGetSize(block);
    if (blockSize >= adjustedSize + sizeof(BlockHeader) + ALIGN_SIZE) {
        block = splitBlock(block, adjustedSize);
    }

    blockSetUsed(block);
    
    stats_.onAllocate(size);
    return reinterpret_cast<uint8_t*>(block) + sizeof(BlockHeader);
}

void TLSFAllocator::deallocate(void* ptr) {
    if (!ptr || !memory_) return;

    BlockHeader* block = reinterpret_cast<BlockHeader*>(
        static_cast<uint8_t*>(ptr) - sizeof(BlockHeader));

    if (blockIsFree(block)) return;

    blockSetFree(block);
    
    block = mergeWithPrev(block);
    block = mergeWithNext(block);
    
    insertBlock(block);

    stats_.onDeallocate(blockGetSize(block));
}

void TLSFAllocator::reset() {
    std::memset(blocks_, 0, sizeof(blocks_));
    std::memset(slBitmap_, 0, sizeof(slBitmap_));
    flBitmap_ = 0;

    BlockHeader* block = static_cast<BlockHeader*>(memory_);
    block->prev_phys = nullptr;
    blockSetSize(block, capacity_ - sizeof(BlockHeader));
    blockSetFree(block);
    block->next_free = nullptr;
    block->prev_free = nullptr;

    insertBlock(block);
    stats_.onReset();
}

void TLSFAllocator::mappingInsert(size_t size, int* fl, int* sl) {
    if (size < SMALL_BLOCK_SIZE) {
        *fl = 0;
        *sl = static_cast<int>(size) / (SMALL_BLOCK_SIZE / SL_INDEX_COUNT);
    } else {
        *fl = fls(static_cast<uint32_t>(size));
        *sl = (static_cast<int>(size) >> (*fl - 4)) - SL_INDEX_COUNT;
        *fl -= 7;
    }
}

void TLSFAllocator::mappingSearch(size_t size, int* fl, int* sl) {
    if (size >= SMALL_BLOCK_SIZE) {
        size += (1 << (fls(static_cast<uint32_t>(size)) - 4)) - 1;
    }
    mappingInsert(size, fl, sl);
}

TLSFAllocator::BlockHeader* TLSFAllocator::searchSuitableBlock(int* fl, int* sl) {
    uint32_t slMap = slBitmap_[*fl] & (~0U << *sl);
    
    if (!slMap) {
        uint32_t flMap = flBitmap_ & (~0U << (*fl + 1));
        if (!flMap) return nullptr;
        
        *fl = ffs(flMap);
        slMap = slBitmap_[*fl];
    }
    
    *sl = ffs(slMap);
    return blocks_[*fl][*sl];
}

void TLSFAllocator::removeBlock(BlockHeader* block) {
    int fl, sl;
    mappingInsert(blockGetSize(block), &fl, &sl);

    if (block->prev_free) {
        block->prev_free->next_free = block->next_free;
    } else {
        blocks_[fl][sl] = block->next_free;
        
        if (!blocks_[fl][sl]) {
            slBitmap_[fl] &= ~(1U << sl);
            if (!slBitmap_[fl]) {
                flBitmap_ &= ~(1U << fl);
            }
        }
    }

    if (block->next_free) {
        block->next_free->prev_free = block->prev_free;
    }
}

void TLSFAllocator::insertBlock(BlockHeader* block) {
    int fl, sl;
    mappingInsert(blockGetSize(block), &fl, &sl);

    block->next_free = blocks_[fl][sl];
    block->prev_free = nullptr;

    if (blocks_[fl][sl]) {
        blocks_[fl][sl]->prev_free = block;
    }

    blocks_[fl][sl] = block;
    flBitmap_ |= (1U << fl);
    slBitmap_[fl] |= (1U << sl);
}

TLSFAllocator::BlockHeader* TLSFAllocator::splitBlock(BlockHeader* block, size_t size) {
    BlockHeader* remaining = reinterpret_cast<BlockHeader*>(
        reinterpret_cast<uint8_t*>(block) + size);

    size_t remainSize = blockGetSize(block) - size;
    
    remaining->prev_phys = block;
    blockSetSize(remaining, remainSize - sizeof(BlockHeader));
    blockSetFree(remaining);

    blockSetSize(block, size - sizeof(BlockHeader));

    insertBlock(remaining);
    return block;
}

TLSFAllocator::BlockHeader* TLSFAllocator::mergeWithPrev(BlockHeader* block) {
    if (blockIsPrevFree(block)) {
        BlockHeader* prev = block->prev_phys;
        removeBlock(prev);
        
        blockSetSize(prev, blockGetSize(prev) + blockGetSize(block) + sizeof(BlockHeader));
        block = prev;
    }
    return block;
}

TLSFAllocator::BlockHeader* TLSFAllocator::mergeWithNext(BlockHeader* block) {
    BlockHeader* next = reinterpret_cast<BlockHeader*>(
        reinterpret_cast<uint8_t*>(block) + blockGetSize(block) + sizeof(BlockHeader));

    uintptr_t nextAddr = reinterpret_cast<uintptr_t>(next);
    uintptr_t memEnd = reinterpret_cast<uintptr_t>(memory_) + capacity_;

    if (nextAddr < memEnd && blockIsFree(next)) {
        removeBlock(next);
        blockSetSize(block, blockGetSize(block) + blockGetSize(next) + sizeof(BlockHeader));
    }

    return block;
}

size_t TLSFAllocator::blockGetSize(const BlockHeader* block) {
    return block->size & BLOCK_SIZE_MASK;
}

void TLSFAllocator::blockSetSize(BlockHeader* block, size_t size) {
    block->size = (block->size & ~BLOCK_SIZE_MASK) | size;
}

bool TLSFAllocator::blockIsFree(const BlockHeader* block) {
    return (block->size & BLOCK_HEADER_FREE_BIT) != 0;
}

void TLSFAllocator::blockSetFree(BlockHeader* block) {
    block->size |= BLOCK_HEADER_FREE_BIT;
}

void TLSFAllocator::blockSetUsed(BlockHeader* block) {
    block->size &= ~BLOCK_HEADER_FREE_BIT;
}

bool TLSFAllocator::blockIsPrevFree(const BlockHeader* block) {
    return (block->size & BLOCK_HEADER_PREV_FREE_BIT) != 0;
}

void TLSFAllocator::blockSetPrevFree(BlockHeader* block) {
    block->size |= BLOCK_HEADER_PREV_FREE_BIT;
}

void TLSFAllocator::blockSetPrevUsed(BlockHeader* block) {
    block->size &= ~BLOCK_HEADER_PREV_FREE_BIT;
}

} // namespace klux

