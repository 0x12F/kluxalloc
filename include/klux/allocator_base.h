#pragma once

#include <cstddef>
#include <cstdint>

namespace klux {

class AllocatorBase {
public:
    virtual ~AllocatorBase() = default;

    virtual void* allocate(size_t size, size_t alignment = 8) = 0;
    virtual void deallocate(void* ptr) = 0;
    virtual void reset() = 0;

    virtual size_t getTotalAllocated() const = 0;
    virtual size_t getPeakUsage() const = 0;
    virtual size_t getAllocationCount() const = 0;

    AllocatorBase(const AllocatorBase&) = delete;
    AllocatorBase& operator=(const AllocatorBase&) = delete;

protected:
    AllocatorBase() = default;
};

template<typename T>
class ScopedAllocation {
public:
    ScopedAllocation(AllocatorBase& allocator, size_t count = 1)
        : allocator_(allocator)
        , ptr_(static_cast<T*>(allocator.allocate(sizeof(T) * count, alignof(T))))
        , count_(count) {
    }

    ~ScopedAllocation() {
        if (ptr_) {
            for (size_t i = 0; i < count_; ++i) {
                ptr_[i].~T();
            }
            allocator_.deallocate(ptr_);
        }
    }

    T* get() { return ptr_; }
    const T* get() const { return ptr_; }
    T& operator*() { return *ptr_; }
    const T& operator*() const { return *ptr_; }
    T* operator->() { return ptr_; }
    const T* operator->() const { return ptr_; }

    ScopedAllocation(const ScopedAllocation&) = delete;
    ScopedAllocation& operator=(const ScopedAllocation&) = delete;

private:
    AllocatorBase& allocator_;
    T* ptr_;
    size_t count_;
};

} // namespace klux

