# PARADIME port for FreeRTOS: the OS layer (mutex, critical section, tick)
# backed by the FreeRTOS kernel, for firmware that runs on the stm32g4 port.
#
# The kernel itself is fetched here, pinned to one release. Its own
# CMakeLists.txt is deliberately NOT used: it always compiles one of the
# portable/MemMang/heap_x.c allocators, and CONSTITUTION.md rule 1 allows no
# heap. SOURCE_SUBDIR points at a directory that does not exist, which makes
# FetchContent_MakeAvailable download the sources without adding the
# kernel's CMake project; paradime_add_freertos_firmware below compiles
# exactly the four kernel files this firmware needs instead.
#
# Kernel release notes: https://github.com/FreeRTOS/FreeRTOS-Kernel/releases
include(FetchContent)
FetchContent_Declare(
    freertos_kernel
    GIT_REPOSITORY https://github.com/FreeRTOS/FreeRTOS-Kernel.git
    GIT_TAG V11.3.3
    GIT_SHALLOW TRUE
    SOURCE_SUBDIR paradime-do-not-add)
FetchContent_MakeAvailable(freertos_kernel)

set(PARADIME_FREERTOS_KERNEL_DIRECTORY
    "${freertos_kernel_SOURCE_DIR}"
    PARENT_SCOPE)

# paradime_add_freertos_firmware(<target> CONFIG_DIRECTORY <dir> SOURCES <sources>...)
#
# Builds a stm32g4 firmware image that runs the FreeRTOS kernel:
#   - CONFIG_DIRECTORY is the folder holding the application's
#     FreeRTOSConfig.h. FreeRTOS is configured per application, at compile
#     time, so the kernel is compiled once per firmware rather than once
#     for the whole repository.
#   - The kernel is an OBJECT library: its objects are always linked, so the
#     strong SVC, PendSV and SysTick handlers in port.c reliably replace the
#     weak defaults in startup.c. It is third-party code, so the paradime
#     warning set is not applied to it, and its headers are included as
#     system headers so they do not trip paradime's warnings either.
#   - The port's critical_section.c replaces the bare-metal PRIMASK version.
function(paradime_add_freertos_firmware target)
    cmake_parse_arguments(PARSE_ARGV 1 argument "" "CONFIG_DIRECTORY" "SOURCES")
    if(NOT argument_CONFIG_DIRECTORY OR NOT argument_SOURCES)
        message(FATAL_ERROR "paradime_add_freertos_firmware needs CONFIG_DIRECTORY and SOURCES")
    endif()

    set(kernel "${PARADIME_FREERTOS_KERNEL_DIRECTORY}")
    set(kernel_port "${kernel}/portable/GCC/ARM_CM4F")

    # tasks.c (scheduler), list.c (its lists), queue.c (queues, and the
    # semaphores and mutexes built on them) and the Cortex-M4F port. Not
    # compiled: timers.c (configUSE_TIMERS is 0), event_groups.c,
    # stream_buffer.c, croutine.c and every heap_x.c.
    add_library(
        ${target}_freertos_kernel OBJECT "${kernel}/tasks.c" "${kernel}/list.c"
                                         "${kernel}/queue.c" "${kernel_port}/port.c")
    target_include_directories(${target}_freertos_kernel SYSTEM PUBLIC "${kernel}/include"
                                                                       "${kernel_port}")
    target_include_directories(${target}_freertos_kernel PUBLIC "${argument_CONFIG_DIRECTORY}")
    # FreeRTOSConfig.h maps configASSERT onto PARADIME_ASSERT.
    target_link_libraries(${target}_freertos_kernel PUBLIC paradime::core)
    set_target_properties(
        ${target}_freertos_kernel
        PROPERTIES C_STANDARD ${PARADIME_C_STANDARD}
                   C_STANDARD_REQUIRED ON
                   C_EXTENSIONS ON)

    paradime_add_firmware_with_critical_section(
        ${target} "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/critical_section.c"
        ${argument_SOURCES} "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/mutex.c"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/tick.c")
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/include")
    target_link_libraries(${target} PRIVATE ${target}_freertos_kernel)
endfunction()
