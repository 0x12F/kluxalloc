#pragma once

#include <cstddef>
#include <cstdint>

namespace klux {
namespace platform {

void* allocateVirtualMemory(size_t size);
void freeVirtualMemory(void* ptr, size_t size);

size_t getPageSize();
size_t alignSize(size_t size, size_t alignment);
bool isAligned(void* ptr, size_t alignment);

void* alignPointer(void* ptr, size_t alignment);
size_t alignForward(size_t address, size_t alignment);

} // namespace platform
} // namespace klux

