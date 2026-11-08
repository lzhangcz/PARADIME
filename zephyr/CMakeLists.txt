# Adds paradime to a Zephyr application's build when CONFIG_PARADIME=y.
# Zephyr runs this file because zephyr/module.yml points at this folder.
#
# zephyr_library_named() creates a static library that Zephyr links into
# the final image, compiled with the application's compiler, flags and
# C standard (CONFIG_STD_C17). zephyr_include_directories() makes the
# headers visible to the application and to every other Zephyr library.
#
# Core's default assert and critical section are left out
# (PARADIME_CORE_DEFAULT_SEAM_SOURCES): the Zephyr port's versions are
# compiled into the same library instead, so there is only one definition
# of each and no archive-ordering question about which one the linker picks.
#
# https://docs.zephyrproject.org/latest/develop/modules.html#build-system-integration
if(CONFIG_PARADIME)
    set(paradime_root ${CMAKE_CURRENT_LIST_DIR}/..)
    include(${paradime_root}/core/sources.cmake)
    list(TRANSFORM PARADIME_CORE_SOURCES PREPEND ${paradime_root}/core/)

    zephyr_library_named(paradime)
    zephyr_library_sources(
        ${PARADIME_CORE_SOURCES}
        ${paradime_root}/ports/zephyr/src/assert_handler.c
        ${paradime_root}/ports/zephyr/src/critical_section.c
        ${paradime_root}/ports/zephyr/src/mutex.c
        ${paradime_root}/ports/zephyr/src/tick.c)
    zephyr_include_directories(${paradime_root}/core/include ${paradime_root}/ports/zephyr/include)
endif()
