# Build Guide

## Prerequisites

- CMake 3.15+
- C++17 compatible compiler
  - Windows: Visual Studio 2019+ or MinGW
  - Linux: GCC 7+ or Clang 5+
  - macOS: Xcode 10+ or Clang 5+

## Windows Build

### Visual Studio (Recommended)
```powershell
cd memory_allocator
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

### MinGW
```bash
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
```

## Linux Build

```bash
cd memory_allocator
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

## macOS Build

```bash
cd memory_allocator
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(sysctl -n hw.ncpu)
```

## Build Options

### Debug Mode (enables leak detection and guard bytes)
```bash
cmake -S . -B build -DKLUX_DEBUG_ALLOCATORS=ON
```

### Disable Tests
```bash
cmake -S . -B build -DKLUX_BUILD_TESTS=OFF
```

### Disable Examples
```bash
cmake -S . -B build -DKLUX_BUILD_EXAMPLES=OFF
```

## Running Tests

```bash
cd build
ctest --output-on-failure
```

Or run individual tests:
```bash
./tests/test_pool
./tests/test_stack
./tests/benchmark
```

## Running Examples

```bash
./examples/game_example
./examples/embedded_example
./examples/hpc_example
```

## Integration into Your Project

### Method 1: Add as Subdirectory
```cmake
add_subdirectory(memory_allocator)
target_link_libraries(your_target PRIVATE klux_allocator)
```

### Method 2: Install and Find
```bash
cmake --install build --prefix /usr/local
```

Then in your CMakeLists.txt:
```cmake
find_package(KluxMemoryAllocator REQUIRED)
target_link_libraries(your_target PRIVATE klux_allocator)
```

## Troubleshooting

### Windows: "Cannot find Visual Studio"
Install Visual Studio 2019 or newer, or use MinGW.

### Linux: "compiler not found"
```bash
sudo apt install build-essential cmake
```

### macOS: "cmake command not found"
```bash
brew install cmake
```

## Performance Notes

- **Release builds are 5-10x faster** than Debug builds
- Use `-DCMAKE_BUILD_TYPE=Release` for production
- Enable LTO for additional 10-20% speedup:
  ```bash
  cmake -S . -B build -DCMAKE_INTERPROCEDURAL_OPTIMIZATION=ON
  ```

