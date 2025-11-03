#ifndef _WIN32

#include "platform.h"
#include <sys/mman.h>
#include <unistd.h>

namespace klux {
namespace platform {

void* allocateVirtualMemory(size_t size) {
    void* ptr = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    return (ptr == MAP_FAILED) ? nullptr : ptr;
}

void freeVirtualMemory(void* ptr, size_t size) {
    if (ptr) {
        munmap(ptr, size);
    }
}

size_t getPageSize() {
    return static_cast<size_t>(sysconf(_SC_PAGESIZE));
}

size_t alignSize(size_t size, size_t alignment) {
    return (size + alignment - 1) & ~(alignment - 1);
}

bool isAligned(void* ptr, size_t alignment) {
    return (reinterpret_cast<uintptr_t>(ptr) & (alignment - 1)) == 0;
}

void* alignPointer(void* ptr, size_t alignment) {
    uintptr_t addr = reinterpret_cast<uintptr_t>(ptr);
    uintptr_t aligned = (addr + alignment - 1) & ~(alignment - 1);
    return reinterpret_cast<void*>(aligned);
}

size_t alignForward(size_t address, size_t alignment) {
    return (address + alignment - 1) & ~(alignment - 1);
}

} // namespace platform
} // namespace klux

#endif

