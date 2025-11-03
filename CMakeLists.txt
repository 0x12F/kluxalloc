cmake_minimum_required(VERSION 3.15)
project(KluxMemoryAllocator VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(KLUX_BUILD_TESTS "Build test suite" ON)
option(KLUX_BUILD_EXAMPLES "Build examples" ON)
option(KLUX_DEBUG_ALLOCATORS "Enable allocation tracking and leak detection" ON)

if(KLUX_DEBUG_ALLOCATORS)
    add_compile_definitions(KLUX_DEBUG_ALLOCATORS)
endif()

if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

set(KLUX_HEADERS
    include/klux/allocator_base.h
    include/klux/allocator_stats.h
    include/klux/allocator_debug.h
    include/klux/pool_allocator.h
    include/klux/stack_allocator.h
    include/klux/arena_allocator.h
    include/klux/linear_allocator.h
    include/klux/freelist_allocator.h
    include/klux/buddy_allocator.h
    include/klux/slab_allocator.h
    include/klux/tlsf_allocator.h
)

set(KLUX_SOURCES
    src/allocator_base.cpp
    src/allocator_stats.cpp
    src/allocator_debug.cpp
    src/pool_allocator.cpp
    src/stack_allocator.cpp
    src/arena_allocator.cpp
    src/linear_allocator.cpp
    src/freelist_allocator.cpp
    src/buddy_allocator.cpp
    src/slab_allocator.cpp
    src/tlsf_allocator.cpp
)

set(PLATFORM_HEADERS
    platform/platform.h
)

if(WIN32)
    set(PLATFORM_SOURCES platform/windows_platform.cpp)
else()
    set(PLATFORM_SOURCES platform/posix_platform.cpp)
endif()

add_library(klux_allocator STATIC
    ${KLUX_HEADERS}
    ${KLUX_SOURCES}
    ${PLATFORM_HEADERS}
    ${PLATFORM_SOURCES}
)

target_include_directories(klux_allocator PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/platform>
    $<INSTALL_INTERFACE:include>
)

if(KLUX_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(KLUX_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

install(TARGETS klux_allocator
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(FILES ${KLUX_HEADERS} DESTINATION include/klux)

