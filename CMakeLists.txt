cmake_minimum_required(VERSION 3.25)

project(
    paradime
    VERSION 0.1.0
    LANGUAGES C)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(ParadimeWarnings)
include(ParadimeStaticAllocation)

# The C standard every paradime target is built with: C17, the 2017
# revision of C11 that fixes defects without adding language features. The
# TI C2000 compiler has no C17 mode (its newest is --c11), so it builds as
# C11; code written for one compiles unchanged as the other.
if(CMAKE_C_COMPILER_ID STREQUAL "TI")
    set(PARADIME_C_STANDARD 11)
else()
    set(PARADIME_C_STANDARD 17)
endif()

option(PARADIME_BUILD_TESTS "Build host unit tests" OFF)

add_subdirectory(core)

option(PARADIME_BUILD_EXAMPLES "Build example applications" OFF)
set(PARADIME_PLATFORM
    "host"
    CACHE STRING "Platform whose port and examples are built (host or stm32g4)")

if(PARADIME_BUILD_EXAMPLES)
    if(PARADIME_PLATFORM STREQUAL "host")
        add_subdirectory(ports/posix)
        add_subdirectory(examples/posix/monitor_demo)
    elseif(PARADIME_PLATFORM STREQUAL "stm32g4")
        # Enabled here, in the scope shared by ports/stm32g4 and the firmware
        # directories below, so CMake's ASM rule variables are visible when
        # each firmware executable (a sibling directory) compiles
        # critical_section.S directly. Enabling it only inside
        # ports/stm32g4/CMakeLists.txt would leave it invisible to those
        # sibling directories.
        enable_language(ASM)
        add_subdirectory(ports/stm32g4)
        add_subdirectory(ports/freertos)
        add_subdirectory(examples/b_g474e_dpow1/blinky)
        add_subdirectory(examples/b_g474e_dpow1/uart_echo)
        add_subdirectory(examples/b_g474e_dpow1/freertos_template)
        # The device side of the hardware-in-the-loop tests, not an example,
        # but it needs the port above, so it builds alongside the examples.
        add_subdirectory(tests/hardware/firmware/test_shell)
    else()
        message(FATAL_ERROR "Unknown PARADIME_PLATFORM: ${PARADIME_PLATFORM}")
    endif()
endif()

if(PARADIME_BUILD_TESTS)
    enable_language(CXX)
    enable_testing()
    add_subdirectory(tests/host)
endif()
