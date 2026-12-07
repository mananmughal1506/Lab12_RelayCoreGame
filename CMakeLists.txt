cmake_minimum_required(VERSION 3.16)
project(CoreRelayStarter LANGUAGES C CXX)

option(RELAY_BUILD_WINDOW "Build the raylib starter window" ON)
set(RELAY_RAYLIB_SOURCE_DIR "" CACHE PATH "Optional path to an unpacked raylib source tree")

add_library(relay_support STATIC src/relay_support.cpp)
target_include_directories(relay_support PUBLIC include)
target_compile_features(relay_support PUBLIC cxx_std_17)

# Simulation code stays independent of raylib so console checks and the window share it.
add_library(relay_core STATIC src/board.cpp src/plan.cpp)
target_link_libraries(relay_core PUBLIC relay_support)

enable_testing()
add_executable(relay_tests tests/test_task1.cpp)
target_link_libraries(relay_tests PRIVATE relay_core)
add_test(NAME relay_tests COMMAND relay_tests)
add_executable(task2_tests tests/test_task2.cpp)
target_link_libraries(task2_tests PRIVATE relay_core)
add_test(NAME task2_tests COMMAND task2_tests)

if(RELAY_BUILD_WINDOW)
    if(RELAY_RAYLIB_SOURCE_DIR)
        set(BUILD_EXAMPLES OFF CACHE BOOL "Build raylib examples" FORCE)
        add_subdirectory("${RELAY_RAYLIB_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/raylib")
    else()
        find_package(raylib CONFIG REQUIRED)
    endif()
    add_executable(core_relay src/main.cpp)
    target_link_libraries(core_relay PRIVATE relay_core raylib)
endif()
