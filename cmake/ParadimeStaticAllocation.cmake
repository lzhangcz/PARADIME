# paradime_check_no_dynamic_allocation(<target>)
#
# Adds a post-build step that fails the build when the target's image
# contains a dynamic memory allocator. See CONSTITUTION.md rule 1 and
# cmake/scripts/check_no_dynamic_allocation.cmake.
set(PARADIME_CHECK_NO_DYNAMIC_ALLOCATION_SCRIPT
    "${CMAKE_CURRENT_LIST_DIR}/scripts/check_no_dynamic_allocation.cmake")

function(paradime_check_no_dynamic_allocation target)
    if(NOT CMAKE_NM)
        message(FATAL_ERROR "paradime_check_no_dynamic_allocation needs CMAKE_NM")
    endif()
    add_custom_command(
        TARGET ${target}
        POST_BUILD
        COMMAND ${CMAKE_COMMAND} -DNM=${CMAKE_NM} -DELF=$<TARGET_FILE:${target}> -P
                ${PARADIME_CHECK_NO_DYNAMIC_ALLOCATION_SCRIPT}
        VERBATIM)
endfunction()
