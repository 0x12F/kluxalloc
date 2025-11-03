#include "klux/pool_allocator.h"
#include <iostream>
#include <cassert>

struct TestObject {
    int x, y, z;
    float data[4];
};

int main() {
    std::cout << "Running Pool Allocator Tests...\n";

    klux::PoolAllocator pool(sizeof(TestObject), 100);

    void* obj1 = pool.allocate(sizeof(TestObject));
    assert(obj1 != nullptr);

    void* obj2 = pool.allocate(sizeof(TestObject));
    assert(obj2 != nullptr);
    assert(obj1 != obj2);

    assert(pool.getAllocationCount() == 2);

    pool.deallocate(obj1);
    assert(pool.getAllocationCount() == 2);

    void* obj3 = pool.allocate(sizeof(TestObject));
    assert(obj3 == obj1);

    pool.reset();
    assert(pool.getFreeBlockCount() == 100);

    for (size_t i = 0; i < 100; ++i) {
        void* obj = pool.allocate(sizeof(TestObject));
        assert(obj != nullptr);
    }

    void* overflow = pool.allocate(sizeof(TestObject));
    assert(overflow == nullptr);

    std::cout << "Pool Allocator: All tests passed!\n";
    return 0;
}

