# Fails when a firmware image contains a dynamic memory allocator.
#
# CONSTITUTION.md rule 1: embedded code uses static allocation only. This
# script makes that rule mechanical. It lists every symbol in the image
# with nm and fails if any allocator entry point is present, whether
# defined (the allocator was linked in) or undefined (something still
# calls it). The list covers the C library (newlib's reentrant _r forms
# included), the system call that grows the C library heap, the FreeRTOS
# heap, and Zephyr's heaps: k_malloc's pool, k_heap objects, and the
# sys_heap allocator underneath both, which is also what Zephyr's C library
# malloc arena is built on. Checking sys_heap_init catches a heap that is
# set up at boot even when nothing in the image calls malloc yet.
#
# Usage:
#   cmake -DNM=<path to nm> -DELF=<path to image> -P check_no_dynamic_allocation.cmake
#   cmake -DCACHE_FILE=<CMakeCache.txt> -DELF=<path to image> -P check_no_dynamic_allocation.cmake
#
# The second form reads the nm path (CMAKE_NM) from a build's CMake cache,
# for builds that must register this check before the toolchain is known
# (the Zephyr template does).
#
# It runs as a post-build step of every paradime firmware target (see
# cmake/ParadimeStaticAllocation.cmake) and can also be run standalone,
# for example on a Zephyr image.

if(NOT DEFINED NM AND DEFINED CACHE_FILE)
    file(STRINGS "${CACHE_FILE}" nm_entry REGEX "^CMAKE_NM:[A-Z]+=")
    string(REGEX REPLACE "^CMAKE_NM:[A-Z]+=" "" NM "${nm_entry}")
endif()
if(NOT NM OR NOT DEFINED ELF)
    message(
        FATAL_ERROR
            "check_no_dynamic_allocation: pass -DELF=<image> and either -DNM=<nm> or -DCACHE_FILE=<CMakeCache.txt>")
endif()

set(paradime_allocation_symbols
    malloc
    free
    calloc
    realloc
    _malloc_r
    _free_r
    _calloc_r
    _realloc_r
    _sbrk
    _sbrk_r
    aligned_alloc
    memalign
    _memalign_r
    posix_memalign
    reallocarray
    pvPortMalloc
    pvPortCalloc
    vPortFree
    k_malloc
    k_free
    k_calloc
    k_aligned_alloc
    k_heap_init
    k_heap_alloc
    k_heap_aligned_alloc
    sys_heap_init
    sys_heap_alloc
    sys_heap_aligned_alloc)

execute_process(
    COMMAND "${NM}" "${ELF}"
    OUTPUT_VARIABLE symbol_listing
    ERROR_VARIABLE nm_error
    RESULT_VARIABLE nm_result)
if(NOT nm_result EQUAL 0)
    message(FATAL_ERROR "check_no_dynamic_allocation: ${NM} failed on ${ELF}: ${nm_error}")
endif()

# Each nm line ends with the symbol name; match the whole name only, so
# that, for example, "free" does not match "paradime_list_free_slot".
string(REPLACE "\n" ";" symbol_lines "${symbol_listing}")
set(found_symbols "")
foreach(line IN LISTS symbol_lines)
    string(REGEX MATCH "[^ \t]+$" name "${line}")
    if(name IN_LIST paradime_allocation_symbols)
        list(APPEND found_symbols "${name}")
    endif()
endforeach()

if(found_symbols)
    list(REMOVE_DUPLICATES found_symbols)
    list(JOIN found_symbols ", " found_text)
    message(
        FATAL_ERROR
            "${ELF} contains dynamic allocation symbols: ${found_text}\n"
            "CONSTITUTION.md rule 1 allows static allocation only. Find what pulls them in "
            "with the linker map file next to the image.")
endif()
