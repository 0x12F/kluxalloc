#include "klux/linear_allocator.h"
#include <iostream>
#include <cassert>

int main() {
    std::cout << "Running Linear Allocator Tests...\n";

    klux::LinearAllocator linear(2048);

    void* ptr1 = linear.allocate(512);
    assert(ptr1 != nullptr);
    assert(linear.getUsed() >= 512);

    void* ptr2 = linear.allocate(1024);
    assert(ptr2 != nullptr);

    linear.deallocate(ptr1);
    assert(linear.getUsed() > 0);

    linear.reset();
    assert(linear.getUsed() == 0);

    void* ptr3 = linear.allocate(512);
    assert(ptr3 == ptr1);

    void* overflow = linear.allocate(2048);
    assert(overflow == nullptr);

    std::cout << "Linear Allocator: All tests passed!\n";
    return 0;
}

