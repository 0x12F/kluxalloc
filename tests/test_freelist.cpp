#include "klux/freelist_allocator.h"
#include <iostream>
#include <cassert>

int main() {
    std::cout << "Running FreeList Allocator Tests...\n";

    klux::FreeListAllocator freelist(4096);

    void* ptr1 = freelist.allocate(256);
    assert(ptr1 != nullptr);

    void* ptr2 = freelist.allocate(512);
    assert(ptr2 != nullptr);

    void* ptr3 = freelist.allocate(128);
    assert(ptr3 != nullptr);

    freelist.deallocate(ptr2);

    void* ptr4 = freelist.allocate(256);
    assert(ptr4 != nullptr);

    freelist.reset();

    void* ptr5 = freelist.allocate(4000);
    assert(ptr5 != nullptr);

    std::cout << "FreeList Allocator: All tests passed!\n";
    return 0;
}

