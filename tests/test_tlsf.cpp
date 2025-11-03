#include "klux/tlsf_allocator.h"
#include <iostream>
#include <cassert>

int main() {
    std::cout << "Running TLSF Allocator Tests...\n";

    klux::TLSFAllocator tlsf(16384);

    void* ptr1 = tlsf.allocate(64);
    assert(ptr1 != nullptr);

    void* ptr2 = tlsf.allocate(128);
    assert(ptr2 != nullptr);

    void* ptr3 = tlsf.allocate(256);
    assert(ptr3 != nullptr);

    tlsf.deallocate(ptr2);

    void* ptr4 = tlsf.allocate(100);
    assert(ptr4 != nullptr);

    tlsf.deallocate(ptr1);
    tlsf.deallocate(ptr3);
    tlsf.deallocate(ptr4);

    void* large = tlsf.allocate(8192);
    assert(large != nullptr);

    tlsf.reset();

    void* ptr5 = tlsf.allocate(512);
    assert(ptr5 != nullptr);

    std::cout << "TLSF Allocator: All tests passed!\n";
    return 0;
}

