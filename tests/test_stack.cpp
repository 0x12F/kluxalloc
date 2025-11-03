#include "klux/stack_allocator.h"
#include <iostream>
#include <cassert>

int main() {
    std::cout << "Running Stack Allocator Tests...\n";

    klux::StackAllocator stack(1024);

    void* ptr1 = stack.allocate(64);
    assert(ptr1 != nullptr);
    assert(stack.getUsed() > 0);

    auto marker = stack.getMarker();

    void* ptr2 = stack.allocate(128);
    assert(ptr2 != nullptr);

    void* ptr3 = stack.allocate(256);
    assert(ptr3 != nullptr);

    stack.freeToMarker(marker);
    assert(stack.getUsed() == marker.offset);

    void* ptr4 = stack.allocate(128);
    assert(ptr4 == ptr2);

    stack.reset();
    assert(stack.getUsed() == 0);

    void* aligned = stack.allocate(17, 16);
    assert(aligned != nullptr);
    assert(reinterpret_cast<uintptr_t>(aligned) % 16 == 0);

    std::cout << "Stack Allocator: All tests passed!\n";
    return 0;
}

