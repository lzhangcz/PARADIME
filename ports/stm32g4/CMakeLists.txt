# The port uses GNU extensions deliberately (section attributes in
# startup.c, the .S critical section); core stays strict ISO C.
enable_language(ASM)

add_library(paradime_port_stm32g4 STATIC src/gpio.c src/tick.c src/uart.c)
add_library(paradime::port_stm32g4 ALIAS paradime_port_stm32g4)

target_include_directories(paradime_port_stm32g4 PUBLIC include)
target_include_directories(paradime_port_stm32g4 PRIVATE src)
target_link_libraries(paradime_port_stm32g4 PUBLIC paradime::core)

set_target_properties(
    paradime_port_stm32g4
    PROPERTIES C_STANDARD ${PARADIME_C_STANDARD}
               C_STANDARD_REQUIRED ON
               C_EXTENSIONS ON)

paradime_apply_warnings(paradime_port_stm32g4)

set(PARADIME_STM32G4_LINKER_SCRIPT
    "${CMAKE_CURRENT_SOURCE_DIR}/linker/stm32g474re.ld"
    PARENT_SCOPE)
set(PARADIME_STM32G4_STARTUP_SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/startup.c"
    PARENT_SCOPE)

# Firmware helper: executable + startup + linker script + binary artifact.
#
# assert_handler.c and critical_section.S are compiled directly into each
# firmware executable (like startup.c) rather than into the port archive.
# References to paradime_assert_fail and the critical-section functions
# originate in core object files. When the linker searches an archive it
# only pulls a member in to satisfy an *already-outstanding* undefined
# reference, and by the time libparadime_port_stm32g4.a is scanned core's
# own default definitions (also archive members, pulled in earlier) have
# already satisfied the symbol — so the port's overrides in the archive are
# never linked in. Object files placed directly on the link line are always
# included, which is why these overrides must be plain sources of the
# executable, not members of a static library.
#
# paradime_add_firmware_with_critical_section takes the critical-section
# source as a parameter, so an RTOS port can supply its own (for example
# one that masks only kernel-aware interrupt priorities) without the
# bare-metal PRIMASK version also being linked, which would define the same
# symbols twice. paradime_add_firmware is the bare-metal form.
function(paradime_add_firmware_with_critical_section target critical_section_source)
    add_executable(
        ${target} ${ARGN} "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/startup.c"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/assert_handler.c" "${critical_section_source}")
    target_link_libraries(${target} PRIVATE paradime::core paradime::port_stm32g4)
    # startup.c #includes "registers.h" from the port's src/ directory;
    # firmware targets do not otherwise see it (only paradime_port_stm32g4's
    # own PRIVATE include path did).
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src")
    target_link_options(
        ${target} PRIVATE
        "-T${CMAKE_CURRENT_FUNCTION_LIST_DIR}/linker/stm32g474re.ld"
        "-Wl,-Map=$<TARGET_FILE_DIR:${target}>/${target}.map")
    set_target_properties(
        ${target}
        PROPERTIES SUFFIX ".elf"
                   C_STANDARD ${PARADIME_C_STANDARD}
                   C_STANDARD_REQUIRED ON
                   C_EXTENSIONS OFF)
    paradime_apply_warnings(${target})
    paradime_check_no_dynamic_allocation(${target})
    add_custom_command(
        TARGET ${target}
        POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${target}>
                $<TARGET_FILE_DIR:${target}>/${target}.bin
        COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${target}>)
endfunction()

function(paradime_add_firmware target)
    paradime_add_firmware_with_critical_section(
        ${target} "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/critical_section.S" ${ARGN})
endfunction()
