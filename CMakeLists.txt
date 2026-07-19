cmake_minimum_required(VERSION 3.25)

project(
    paradime
    VERSION 0.1.0
    LANGUAGES C)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(ParadimeWarnings)

option(PARADIME_BUILD_TESTS "Build host unit tests" OFF)

add_subdirectory(core)

option(PARADIME_BUILD_EXAMPLES "Build example applications" OFF)

if(PARADIME_BUILD_EXAMPLES)
    add_subdirectory(ports/posix)
    add_subdirectory(examples/posix/monitor_demo)
endif()

if(PARADIME_BUILD_TESTS)
    enable_language(CXX)
    enable_testing()
    add_subdirectory(tests/host)
endif()
