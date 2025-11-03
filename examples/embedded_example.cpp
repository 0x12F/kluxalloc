#include "klux/tlsf_allocator.h"
#include "klux/linear_allocator.h"
#include <iostream>
#include <chrono>

struct SensorData {
    uint32_t timestamp;
    float temperature;
    float humidity;
    float pressure;
};

struct ControlCommand {
    uint8_t deviceId;
    uint8_t command;
    uint16_t value;
};

int main() {
    std::cout << "=== Embedded System Memory Management Example ===\n\n";

    klux::TLSFAllocator tlsf(64 * 1024);
    std::cout << "Initialized TLSF allocator: 64 KB\n";
    std::cout << "TLSF provides O(1) constant-time allocation/deallocation\n";
    std::cout << "Ideal for real-time systems with strict timing constraints\n\n";

    std::cout << "Simulating sensor data acquisition...\n";
    
    auto start = std::chrono::high_resolution_clock::now();

    SensorData* readings[100];
    for (int i = 0; i < 100; ++i) {
        void* memory = tlsf.allocate(sizeof(SensorData));
        readings[i] = new(memory) SensorData{
            static_cast<uint32_t>(i),
            20.0f + (i % 10),
            45.0f + (i % 15),
            1013.25f
        };
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);

    std::cout << "100 allocations completed in " << duration.count() << " us\n";
    std::cout << "Average: " << duration.count() / 100.0 << " us per allocation\n\n";

    std::cout << "Processing sensor data...\n";
    float avgTemp = 0.0f;
    for (int i = 0; i < 100; ++i) {
        avgTemp += readings[i]->temperature;
    }
    avgTemp /= 100.0f;
    std::cout << "Average temperature: " << avgTemp << " C\n\n";

    std::cout << "Deallocating sensor data...\n";
    for (int i = 0; i < 100; ++i) {
        tlsf.deallocate(readings[i]);
    }

    klux::LinearAllocator logBuffer(4096);
    std::cout << "\nCreated log buffer (Linear allocator): 4 KB\n";
    std::cout << "Linear allocators are perfect for circular buffers\n";
    std::cout << "and append-only logs in embedded systems\n\n";

    void* logEntry1 = logBuffer.allocate(64);
    void* logEntry2 = logBuffer.allocate(64);
    void* logEntry3 = logBuffer.allocate(64);
    (void)logEntry1; (void)logEntry2; (void)logEntry3;

    std::cout << "Log buffer used: " << logBuffer.getUsed() << " / " 
              << logBuffer.getCapacity() << " bytes\n";

    std::cout << "\n=== Embedded Example Complete ===\n";
    std::cout << "Memory stats:\n";
    std::cout << "  TLSF total allocated: " << tlsf.getTotalAllocated() << " bytes\n";
    std::cout << "  TLSF peak usage: " << tlsf.getPeakUsage() << " bytes\n";
    std::cout << "  TLSF allocations: " << tlsf.getAllocationCount() << "\n";

    return 0;
}

