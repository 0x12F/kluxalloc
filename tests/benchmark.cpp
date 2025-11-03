#include "klux/pool_allocator.h"
#include "klux/stack_allocator.h"
#include "klux/arena_allocator.h"
#include "klux/linear_allocator.h"
#include "klux/freelist_allocator.h"
#include "klux/buddy_allocator.h"
#include "klux/slab_allocator.h"
#include "klux/tlsf_allocator.h"
#include <iostream>
#include <chrono>
#include <vector>
#include <cstdlib>

template<typename Allocator>
void benchmarkAllocator(const char* name, Allocator& allocator, size_t iterations) {
    std::vector<void*> ptrs;
    ptrs.reserve(iterations);

    auto start = std::chrono::high_resolution_clock::now();

    for (size_t i = 0; i < iterations; ++i) {
        size_t size = 16 + (rand() % 256);
        void* ptr = allocator.allocate(size);
        if (ptr) ptrs.push_back(ptr);
    }

    for (void* ptr : ptrs) {
        allocator.deallocate(ptr);
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);

    std::cout << name << ": " << duration.count() << " us (" 
              << iterations << " iterations)\n";
}

int main() {
    const size_t ITERATIONS = 10000;

    std::cout << "Running Allocator Benchmarks...\n\n";

    klux::PoolAllocator pool(256, 10000);
    benchmarkAllocator("Pool", pool, ITERATIONS);

    klux::StackAllocator stack(1024 * 1024);
    benchmarkAllocator("Stack", stack, ITERATIONS);

    klux::ArenaAllocator arena(1024 * 1024);
    benchmarkAllocator("Arena", arena, ITERATIONS);

    klux::LinearAllocator linear(1024 * 1024);
    benchmarkAllocator("Linear", linear, ITERATIONS);

    klux::FreeListAllocator freelist(1024 * 1024);
    benchmarkAllocator("FreeList", freelist, ITERATIONS);

    klux::BuddyAllocator buddy(1024 * 1024);
    benchmarkAllocator("Buddy", buddy, ITERATIONS);

    std::vector<klux::SlabAllocator::SlabConfig> configs = {
        {16, 1024}, {32, 512}, {64, 256}, {128, 128}, {256, 64}
    };
    klux::SlabAllocator slab(configs);
    benchmarkAllocator("Slab", slab, ITERATIONS);

    klux::TLSFAllocator tlsf(1024 * 1024);
    benchmarkAllocator("TLSF", tlsf, ITERATIONS);

    return 0;
}

