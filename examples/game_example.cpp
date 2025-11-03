#include "klux/pool_allocator.h"
#include "klux/stack_allocator.h"
#include "klux/arena_allocator.h"
#include <iostream>
#include <vector>

struct Entity {
    float position[3];
    float velocity[3];
    int health;
    int id;

    Entity(int entityId) : health(100), id(entityId) {
        for (int i = 0; i < 3; ++i) {
            position[i] = 0.0f;
            velocity[i] = 0.0f;
        }
    }

    ~Entity() {
        std::cout << "Entity " << id << " destroyed\n";
    }
};

struct Particle {
    float position[3];
    float color[4];
    float lifetime;
};

int main() {
    std::cout << "=== Game Engine Memory Management Example ===\n\n";

    klux::PoolAllocator entityPool(sizeof(Entity), 1000);
    std::cout << "Created entity pool: 1000 entities, " 
              << sizeof(Entity) << " bytes each\n";

    klux::PoolAllocator particlePool(sizeof(Particle), 5000);
    std::cout << "Created particle pool: 5000 particles\n\n";

    klux::StackAllocator frameAllocator(1024 * 1024);
    std::cout << "Created frame allocator: 1 MB\n\n";

    std::vector<Entity*> entities;
    std::cout << "Spawning 100 entities...\n";
    for (int i = 0; i < 100; ++i) {
        void* memory = entityPool.allocate(sizeof(Entity));
        Entity* entity = new(memory) Entity(i);
        entities.push_back(entity);
    }

    std::cout << "Entity pool stats:\n";
    std::cout << "  Total allocated: " << entityPool.getTotalAllocated() << " bytes\n";
    std::cout << "  Peak usage: " << entityPool.getPeakUsage() << " bytes\n";
    std::cout << "  Allocations: " << entityPool.getAllocationCount() << "\n";
    std::cout << "  Free blocks: " << entityPool.getFreeBlockCount() << "\n\n";

    auto marker = frameAllocator.getMarker();

    std::cout << "Frame " << 1 << ": Allocating temporary data...\n";
    void* tempData1 = frameAllocator.allocate(1024);
    void* tempData2 = frameAllocator.allocate(2048);
    (void)tempData1; (void)tempData2;
    std::cout << "  Frame memory used: " << frameAllocator.getUsed() << " bytes\n";

    std::cout << "End of frame: Releasing frame allocations...\n";
    frameAllocator.freeToMarker(marker);
    std::cout << "  Frame memory used: " << frameAllocator.getUsed() << " bytes\n\n";

    std::cout << "Destroying first 50 entities...\n";
    for (int i = 0; i < 50; ++i) {
        entities[i]->~Entity();
        entityPool.deallocate(entities[i]);
    }

    std::cout << "\nFree blocks after destruction: " 
              << entityPool.getFreeBlockCount() << "\n\n";

    std::cout << "=== Game Example Complete ===\n";
    return 0;
}

