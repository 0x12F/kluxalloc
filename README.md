# Klux Memory Allocator Framework

![C++](https://img.shields.io/badge/c++-%2300599C.svg?style=for-the-badge&logo=c%2B%2B&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-%23008FBA.svg?style=for-the-badge&logo=cmake&logoColor=white)
![License](https://img.shields.io/badge/license-MIT-blue.svg?style=for-the-badge)

Cross-platform C++ memory allocator framework designed for embedded systems and computing applications.

This framework prioritizes **clean, simple, and maintainable code** over clever tricks. Every allocator has a single, well-defined purpose and is implemented with clarity in mind.

## Features

- **8 Specialized Allocators** - Each optimized for specific use cases
- **Cross-Platform** - Windows, Linux, and macOS support
- **Zero External Dependencies** - Only C++17 standard library
- **Debug & Profiling Tools** - Memory leak detection, guard bytes, statistics
- **Single-Threaded** - Simple and fast (multi-threading can be added later)
- **Game-Ready** - Pool and stack allocators for frame-based memory management
- **Real-Time Safe** - TLSF allocator with O(1) constant-time operations

## Allocator Types

### 1. Linear Allocator
**Use Case:** Single-pass allocation, circular buffers

```cpp
klux::LinearAllocator linear(1024);
void* data = linear.allocate(256);
linear.reset(); // Clear everything
```

**Characteristics:**
- Fastest allocation (bump pointer)
- No individual deallocation
- Perfect for temporary data

---

### 2. Stack Allocator
**Use Case:** Frame-based allocation, LIFO data structures

```cpp
klux::StackAllocator stack(1024 * 1024);
auto marker = stack.getMarker();

void* frameData = stack.allocate(512);
// ... use data ...

stack.freeToMarker(marker); // Rewind to marker
```

**Characteristics:**
- LIFO (Last-In-First-Out) semantics
- Marker-based unwinding
- Ideal for per-frame game allocations

---

### 3. Pool Allocator
**Use Case:** Game objects, frequent allocation/deallocation of same-sized objects

```cpp
klux::PoolAllocator pool(sizeof(Enemy), 1000);

Enemy* enemy = new(pool.allocate()) Enemy();
enemy->~Enemy();
pool.deallocate(enemy);
```

**Characteristics:**
- Fixed-size blocks
- O(1) allocation and deallocation
- Cache-friendly layout
- No fragmentation

---

### 4. Arena Allocator
**Use Case:** Batch allocations, level loading, temporary computations

```cpp
klux::ArenaAllocator arena(65536);

void* obj1 = arena.allocate(100);
void* obj2 = arena.allocate(200);

arena.reset(); // Free everything at once
```

**Characteristics:**
- Bump pointer with multiple chunks
- Grows dynamically as needed
- Ultra-fast reset operation
- Perfect for loading levels/scenes

---

### 5. FreeList Allocator
**Use Case:** General-purpose allocation with varied sizes

```cpp
klux::FreeListAllocator freelist(1024 * 1024, 
    klux::FreeListAllocator::PlacementPolicy::BestFit);

void* small = freelist.allocate(64);
void* large = freelist.allocate(2048);
freelist.deallocate(small);
```

**Characteristics:**
- First-fit or best-fit strategies
- Block coalescing to reduce fragmentation
- Individual deallocation support

---

### 6. Buddy Allocator
**Use Case:** Systems requiring power-of-2 sizes, low fragmentation

```cpp
klux::BuddyAllocator buddy(8192);

void* block = buddy.allocate(128); // Rounds to 128 (2^7)
buddy.deallocate(block);
```

**Characteristics:**
- Power-of-2 block sizes
- O(log n) allocation/deallocation
- Low external fragmentation
- Buddy block merging

---

### 7. Slab Allocator
**Use Case:** Multiple common sizes, cache-friendly allocation

```cpp
std::vector<klux::SlabAllocator::SlabConfig> configs = {
    {16, 1024}, {32, 512}, {64, 256}
};
klux::SlabAllocator slab(configs);

void* small = slab.allocate(20); // Uses 32-byte slab
```

**Characteristics:**
- Pre-configured size classes
- Cache coloring support
- Kernel-style design
- Minimal fragmentation

---

### 8. TLSF Allocator
**Use Case:** Embedded systems, real-time applications

```cpp
klux::TLSFAllocator tlsf(64 * 1024);

void* data = tlsf.allocate(256); // O(1) guaranteed
tlsf.deallocate(data);           // O(1) guaranteed
```

**Characteristics:**
- **O(1) constant-time** allocation and deallocation
- Two-Level Segregated Fit algorithm
- Deterministic performance
- Ideal for real-time constraints

---

## Quick Start

### Building

**Windows:**
```powershell
cmake -S memory_allocator -B memory_allocator/build -G "Visual Studio 17 2022" -A x64
cmake --build memory_allocator/build --config Release
```

**Linux/macOS:**
```bash
cmake -S memory_allocator -B memory_allocator/build
cmake --build memory_allocator/build
```

### Running Tests
```bash
cd memory_allocator/build
ctest --output-on-failure
```

### Running Examples
```bash
./examples/game_example
./examples/embedded_example
./examples/hpc_example
```

---

## Usage Examples

### Game Engine Pattern
```cpp
// Setup
klux::PoolAllocator entityPool(sizeof(Entity), 10000);
klux::StackAllocator frameAlloc(1 * 1024 * 1024);

// Game loop
while (running) {
    auto marker = frameAlloc.getMarker();
    
    // Allocate frame-temporary data
    void* tempData = frameAlloc.allocate(1024);
    
    // Process entities (from pool)
    Entity* enemy = new(entityPool.allocate()) Enemy();
    
    // End of frame
    frameAlloc.freeToMarker(marker);
}
```

### Embedded System Pattern
```cpp
// Real-time sensor processing
klux::TLSFAllocator rtAlloc(64 * 1024);

void onSensorInterrupt() {
    // O(1) guaranteed - no jitter
    SensorData* data = static_cast<SensorData*>(
        rtAlloc.allocate(sizeof(SensorData)));
    
    processData(data);
    rtAlloc.deallocate(data);
}
```

### HPC Batch Processing
```cpp
// Scientific computation
klux::ArenaAllocator computeArena(64 * 1024 * 1024);

void processDataset() {
    // Allocate working memory
    Matrix* matrices[100];
    for (int i = 0; i < 100; ++i) {
        matrices[i] = new(computeArena.allocate(sizeof(Matrix))) 
            Matrix(1000, 1000, computeArena);
    }
    
    // Compute...
    
    // Instant cleanup
    computeArena.reset();
}
```

---

## Debug & Profiling

### Enable Debug Mode
```cmake
cmake -DKLUX_DEBUG_ALLOCATORS=ON ...
```

### Track Allocations
```cpp
#ifdef KLUX_DEBUG_ALLOCATORS
klux::LeakDetector detector;

void* ptr = allocator.allocate(256);
detector.trackAllocation(ptr, 256, KLUX_ALLOC_INFO);

// ... code ...

detector.printLeaks(); // Shows file:line of leaks
#endif
```

### Export Statistics
```cpp
klux::StatsTracker stats;
// ... allocations ...
stats.exportToCSV("allocator_stats.csv");
```

---

## Choosing the Right Allocator

**Game Objects (frequent create/destroy)?**  
→ Use **Pool Allocator**

**Per-frame temporary data?**  
→ Use **Stack Allocator**

**Level loading / scene data?**  
→ Use **Arena Allocator**

**Varied sizes with deallocation?**  
→ Use **FreeList Allocator**

**Embedded / real-time constraints?**  
→ Use **TLSF Allocator**

**Simple append-only buffer?**  
→ Use **Linear Allocator**

**Multiple common sizes?**  
→ Use **Slab Allocator**

**Power-of-2 sizes?**  
→ Use **Buddy Allocator**

---

## Architecture

```
memory_allocator/
├── include/klux/          # Public headers
├── src/                   # Implementation
├── platform/              # OS-specific code
├── tests/                 # Unit tests + benchmarks
└── examples/              # Usage examples
```

All OS-specific code is isolated in `platform/` with clean abstractions.

---

## Design Principles

1. **Single Responsibility** - Each allocator does one thing well
2. **No Magic** - Clear, readable code over clever tricks
3. **Minimal Overhead** - Lean implementations
4. **Platform Isolation** - Clean separation of OS-specific code
5. **Debug-Friendly** - Comprehensive tracking and diagnostics

---

## TODO'S:

- [ ] Thread-safe versions (per-thread caches, lock-free structures)
- [ ] STL allocator adapters

---

## License

MIT License - Free for commercial and personal use.

---

## Credits

Built by **KluxTech** - A team passionate about performance, security, and clean code.

"Simplicity is the ultimate sophistication." - Leonardo da Vinci

---

## Star History

If this project helped you, consider giving it a ⭐ on GitHub!



