# Zephyr template: a freestanding Zephyr application (it lives outside the
# Zephyr tree and the west workspace). Build it with west from the
# workspace; see docs/toolchain.md, "Zephyr (for the Zephyr template)".
#
# Compared with the FreeRTOS template, this file is short because Zephyr's
# build system does the work: find_package(Zephyr) reads the board
# definition, the device tree (board .dts + app.overlay) and the Kconfig
# options (prj.conf), generates headers from them, and builds the kernel,
# drivers and modules into one image.
# https://docs.zephyrproject.org/latest/develop/application/index.html
cmake_minimum_required(VERSION 3.20.0)

# This repository is a Zephyr module (zephyr/module.yml at its root). Listing
# it here, before find_package, lets Zephyr find it wherever the west
# workspace lives. CONFIG_PARADIME=y in prj.conf then turns it on.
get_filename_component(paradime_root "${CMAKE_CURRENT_SOURCE_DIR}/../../.." ABSOLUTE)
list(APPEND ZEPHYR_EXTRA_MODULES ${paradime_root})

# CONSTITUTION.md rule 1: fail the build if an allocator reaches the image.
# Zephyr runs the commands in the extra_post_build_commands property after
# linking zephyr.elf. It reads that property inside find_package(Zephyr)
# below, so the command must be registered first, before the toolchain (and
# with it the path to nm) is known; the script reads that path from the
# build's CMakeCache.txt when it runs.
set_property(
    GLOBAL APPEND
    PROPERTY extra_post_build_commands
             COMMAND
             ${CMAKE_COMMAND}
             -DCACHE_FILE=${CMAKE_BINARY_DIR}/CMakeCache.txt
             -DELF=${CMAKE_BINARY_DIR}/zephyr/zephyr.elf
             -P
             ${paradime_root}/cmake/scripts/check_no_dynamic_allocation.cmake)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(zephyr_template LANGUAGES C)

target_sources(app PRIVATE main.c)
