#include "klux/allocator_debug.h"
#include <algorithm>
#include <cstring>
#include <chrono>
#include <iostream>

namespace klux {

LeakDetector::LeakDetector() = default;
LeakDetector::~LeakDetector() = default;

void LeakDetector::trackAllocation(void* ptr, size_t size, const char* file, int line) {
    if (!ptr) return;

    auto now = std::chrono::steady_clock::now();
    uint64_t timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count();

    allocations_.push_back({ptr, size, file, line, timestamp});
}

void LeakDetector::trackDeallocation(void* ptr) {
    if (!ptr) return;

    auto it = std::find_if(allocations_.begin(), allocations_.end(),
        [ptr](const AllocationInfo& info) { return info.ptr == ptr; });

    if (it != allocations_.end()) {
        allocations_.erase(it);
    }
}

void LeakDetector::clear() {
    allocations_.clear();
}

size_t LeakDetector::getLeakCount() const {
    return allocations_.size();
}

std::vector<AllocationInfo> LeakDetector::getLeaks() const {
    return allocations_;
}

void LeakDetector::printLeaks() const {
    if (allocations_.empty()) {
        std::cout << "No memory leaks detected.\n";
        return;
    }

    std::cout << "Memory leaks detected: " << allocations_.size() << "\n";
    for (const auto& info : allocations_) {
        std::cout << "  Leak: " << info.size << " bytes at " << info.ptr;
        if (info.file) {
            std::cout << " (" << info.file << ":" << info.line << ")";
        }
        std::cout << "\n";
    }
}

void* GuardedMemory::addGuards(void* ptr, size_t userSize) {
    if (!ptr) return nullptr;

    uint8_t* base = static_cast<uint8_t*>(ptr);
    
    std::memcpy(base, &GUARD_PATTERN, GUARD_SIZE);
    
    uint8_t* userPtr = base + GUARD_SIZE;
    
    std::memcpy(userPtr + userSize, &GUARD_PATTERN, GUARD_SIZE);
    
    return userPtr;
}

void* GuardedMemory::getUserPointer(void* guardedPtr) {
    if (!guardedPtr) return nullptr;
    return static_cast<uint8_t*>(guardedPtr) - GUARD_SIZE;
}

bool GuardedMemory::checkGuards(void* guardedPtr, size_t userSize) {
    if (!guardedPtr) return false;

    uint8_t* userPtr = static_cast<uint8_t*>(guardedPtr);
    uint8_t* base = userPtr - GUARD_SIZE;

    uint32_t frontGuard;
    std::memcpy(&frontGuard, base, GUARD_SIZE);
    if (frontGuard != GUARD_PATTERN) return false;

    uint32_t backGuard;
    std::memcpy(&backGuard, userPtr + userSize, GUARD_SIZE);
    if (backGuard != GUARD_PATTERN) return false;

    return true;
}

size_t GuardedMemory::getTotalSize(size_t userSize) {
    return userSize + 2 * GUARD_SIZE;
}

} // namespace klux

