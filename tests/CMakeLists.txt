add_executable(test_pool test_pool.cpp)
target_link_libraries(test_pool PRIVATE klux_allocator)

add_executable(test_stack test_stack.cpp)
target_link_libraries(test_stack PRIVATE klux_allocator)

add_executable(test_arena test_arena.cpp)
target_link_libraries(test_arena PRIVATE klux_allocator)

add_executable(test_linear test_linear.cpp)
target_link_libraries(test_linear PRIVATE klux_allocator)

add_executable(test_freelist test_freelist.cpp)
target_link_libraries(test_freelist PRIVATE klux_allocator)

add_executable(test_buddy test_buddy.cpp)
target_link_libraries(test_buddy PRIVATE klux_allocator)

add_executable(test_slab test_slab.cpp)
target_link_libraries(test_slab PRIVATE klux_allocator)

add_executable(test_tlsf test_tlsf.cpp)
target_link_libraries(test_tlsf PRIVATE klux_allocator)

add_executable(benchmark benchmark.cpp)
target_link_libraries(benchmark PRIVATE klux_allocator)

add_test(NAME PoolAllocatorTest COMMAND test_pool)
add_test(NAME StackAllocatorTest COMMAND test_stack)
add_test(NAME ArenaAllocatorTest COMMAND test_arena)
add_test(NAME LinearAllocatorTest COMMAND test_linear)
add_test(NAME FreeListAllocatorTest COMMAND test_freelist)
add_test(NAME BuddyAllocatorTest COMMAND test_buddy)
add_test(NAME SlabAllocatorTest COMMAND test_slab)
add_test(NAME TLSFAllocatorTest COMMAND test_tlsf)

