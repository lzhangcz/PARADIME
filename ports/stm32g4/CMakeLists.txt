# The port uses GNU extensions deliberately (section attributes in
# startup.c, the .S critical section); core stays strict C99.
enable_language(ASM)

add_library(paradime_port_stm32g4 STATIC src/gpio.c src/tick.c src/uart.c
                                         src/assert_handler.c src/critical_section.S)
add_library(paradime::port_stm32g4 ALIAS paradime_port_stm32g4)

target_include_directories(paradime_port_stm32g4 PUBLIC include)
target_include_directories(paradime_port_stm32g4 PRIVATE src)
target_link_libraries(paradime_port_stm32g4 PUBLIC paradime::core)

set_target_properties(
    paradime_port_stm32g4
    PROPERTIES C_STANDARD 99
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
function(paradime_add_firmware target)
    add_executable(${target} ${ARGN} "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/startup.c")
    target_link_libraries(${target} PRIVATE paradime::core paradime::port_stm32g4)
    target_link_options(
        ${target} PRIVATE
        "-T${CMAKE_CURRENT_FUNCTION_LIST_DIR}/linker/stm32g474re.ld"
        "-Wl,-Map=$<TARGET_FILE_DIR:${target}>/${target}.map")
    set_target_properties(
        ${target}
        PROPERTIES SUFFIX ".elf"
                   C_STANDARD 99
                   C_STANDARD_REQUIRED ON
                   C_EXTENSIONS OFF)
    paradime_apply_warnings(${target})
    add_custom_command(
        TARGET ${target}
        POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${target}>
                $<TARGET_FILE_DIR:${target}>/${target}.bin
        COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${target}>)
endfunction()
