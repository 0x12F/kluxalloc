#include "klux/arena_allocator.h"
#include <iostream>
#include <cassert>

int main() {
    std::cout << "Running Arena Allocator Tests...\n";

    klux::ArenaAllocator arena(1024);

    void* ptr1 = arena.allocate(256);
    assert(ptr1 != nullptr);
    assert(arena.getChunkCount() == 1);

    void* ptr2 = arena.allocate(512);
    assert(ptr2 != nullptr);

    void* ptr3 = arena.allocate(512);
    assert(ptr3 != nullptr);
    assert(arena.getChunkCount() == 2);

    arena.reset();
    assert(arena.getChunkCount() == 2);

    void* ptr4 = arena.allocate(256);
    assert(ptr4 == ptr1);

    void* large = arena.allocate(4096);
    assert(large != nullptr);
    assert(arena.getChunkCount() == 3);

    std::cout << "Arena Allocator: All tests passed!\n";
    return 0;
}

