add_library(paradime_port_posix STATIC src/tick.c)
add_library(paradime::port_posix ALIAS paradime_port_posix)

target_include_directories(paradime_port_posix PUBLIC include)
target_link_libraries(paradime_port_posix PUBLIC paradime::core)
target_compile_definitions(paradime_port_posix PRIVATE _POSIX_C_SOURCE=200809L)

set_target_properties(
    paradime_port_posix
    PROPERTIES C_STANDARD ${PARADIME_C_STANDARD}
               C_STANDARD_REQUIRED ON
               C_EXTENSIONS OFF)

paradime_apply_warnings(paradime_port_posix)
