#include "klux/arena_allocator.h"
#include "klux/buddy_allocator.h"
#include <iostream>
#include <vector>
#include <chrono>
#include <cmath>

struct Matrix {
    float* data;
    size_t rows;
    size_t cols;

    Matrix(size_t r, size_t c, klux::AllocatorBase& allocator) 
        : rows(r), cols(c) {
        data = static_cast<float*>(allocator.allocate(rows * cols * sizeof(float)));
        for (size_t i = 0; i < rows * cols; ++i) {
            data[i] = 0.0f;
        }
    }
};

struct Vector3D {
    float x, y, z;

    float magnitude() const {
        return std::sqrt(x*x + y*y + z*z);
    }
};

int main() {
    std::cout << "=== High-Performance Computing Example ===\n\n";

    klux::ArenaAllocator computeArena(64 * 1024 * 1024);
    std::cout << "Created compute arena: 64 MB\n";
    std::cout << "Arena allocators are ideal for batch computations\n";
    std::cout << "where you process data and discard everything at once\n\n";

    std::cout << "Phase 1: Large matrix operations\n";
    
    auto start = std::chrono::high_resolution_clock::now();

    std::vector<Matrix*> matrices;
    for (int i = 0; i < 10; ++i) {
        void* memory = computeArena.allocate(sizeof(Matrix));
        matrices.push_back(new(memory) Matrix(1000, 1000, computeArena));
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    std::cout << "Allocated 10 matrices (1000x1000) in " << duration.count() << " ms\n";
    std::cout << "Total memory used: " << computeArena.getTotalAllocated() / (1024*1024) << " MB\n";
    std::cout << "Chunk count: " << computeArena.getChunkCount() << "\n\n";

    std::cout << "Phase 2: Vector field computation\n";
    
    klux::BuddyAllocator vectorPool(16 * 1024 * 1024);
    std::cout << "Created buddy allocator: 16 MB\n";
    std::cout << "Buddy allocators minimize fragmentation for varied sizes\n\n";

    start = std::chrono::high_resolution_clock::now();

    std::vector<Vector3D*> vectors;
    for (int i = 0; i < 100000; ++i) {
        void* memory = vectorPool.allocate(sizeof(Vector3D));
        Vector3D* v = new(memory) Vector3D{
            static_cast<float>(i % 100),
            static_cast<float>((i / 100) % 100),
            static_cast<float>((i / 10000) % 100)
        };
        vectors.push_back(v);
    }

    float totalMagnitude = 0.0f;
    for (auto* v : vectors) {
        totalMagnitude += v->magnitude();
    }

    end = std::chrono::high_resolution_clock::now();
    duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    std::cout << "Processed 100,000 vectors in " << duration.count() << " ms\n";
    std::cout << "Total magnitude: " << totalMagnitude << "\n";
    std::cout << "Buddy allocator peak usage: " << vectorPool.getPeakUsage() / (1024*1024) << " MB\n\n";

    std::cout << "Phase 3: Cleanup\n";
    start = std::chrono::high_resolution_clock::now();
    
    computeArena.reset();
    
    end = std::chrono::high_resolution_clock::now();
    auto resetTime = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    
    std::cout << "Arena reset in " << resetTime.count() << " us\n";
    std::cout << "Instant cleanup of all matrices - perfect for batch processing!\n\n";

    std::cout << "=== HPC Example Complete ===\n";
    return 0;
}

