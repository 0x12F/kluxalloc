#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include <string>

namespace klux {

#ifdef KLUX_DEBUG_ALLOCATORS
#define KLUX_ALLOC_INFO __FILE__, __LINE__
#else
#define KLUX_ALLOC_INFO nullptr, 0
#endif

struct AllocationInfo {
    void* ptr;
    size_t size;
    const char* file;
    int line;
    uint64_t timestamp;
};

class LeakDetector {
public:
    LeakDetector();
    ~LeakDetector();

    void trackAllocation(void* ptr, size_t size, const char* file, int line);
    void trackDeallocation(void* ptr);
    void clear();

    size_t getLeakCount() const;
    std::vector<AllocationInfo> getLeaks() const;
    void printLeaks() const;

private:
    std::vector<AllocationInfo> allocations_;
};

class GuardedMemory {
public:
    static constexpr uint32_t GUARD_PATTERN = 0xDEADBEEF;
    static constexpr size_t GUARD_SIZE = sizeof(uint32_t);

    static void* addGuards(void* ptr, size_t userSize);
    static void* getUserPointer(void* guardedPtr);
    static bool checkGuards(void* guardedPtr, size_t userSize);
    static size_t getTotalSize(size_t userSize);
};

} // namespace klux

