add_executable(game_example game_example.cpp)
target_link_libraries(game_example PRIVATE klux_allocator)

add_executable(embedded_example embedded_example.cpp)
target_link_libraries(embedded_example PRIVATE klux_allocator)

add_executable(hpc_example hpc_example.cpp)
target_link_libraries(hpc_example PRIVATE klux_allocator)

