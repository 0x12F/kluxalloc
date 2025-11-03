#include "klux/slab_allocator.h"
#include <iostream>
#include <cassert>

int main() {
    std::cout << "Running Slab Allocator Tests...\n";

    std::vector<klux::SlabAllocator::SlabConfig> configs = {
        {16, 64},
        {32, 32},
        {64, 16},
        {128, 8}
    };

    klux::SlabAllocator slab(configs);

    void* small = slab.allocate(16);
    assert(small != nullptr);

    void* medium = slab.allocate(48);
    assert(medium != nullptr);

    void* large = slab.allocate(100);
    assert(large != nullptr);

    slab.deallocate(small);
    slab.deallocate(medium);
    slab.deallocate(large);

    slab.reset();

    void* ptr = slab.allocate(32);
    assert(ptr != nullptr);

    std::cout << "Slab Allocator: All tests passed!\n";
    return 0;
}

