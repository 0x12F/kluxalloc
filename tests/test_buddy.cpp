#include "klux/buddy_allocator.h"
#include <iostream>
#include <cassert>

int main() {
    std::cout << "Running Buddy Allocator Tests...\n";

    klux::BuddyAllocator buddy(8192);

    void* ptr1 = buddy.allocate(128);
    assert(ptr1 != nullptr);

    void* ptr2 = buddy.allocate(256);
    assert(ptr2 != nullptr);

    void* ptr3 = buddy.allocate(512);
    assert(ptr3 != nullptr);

    buddy.deallocate(ptr1);
    buddy.deallocate(ptr2);
    buddy.deallocate(ptr3);

    buddy.reset();

    void* large = buddy.allocate(4096);
    assert(large != nullptr);

    std::cout << "Buddy Allocator: All tests passed!\n";
    return 0;
}

