add_executable(monitor_demo main.c)
target_link_libraries(monitor_demo PRIVATE paradime::core paradime::port_posix)
target_compile_definitions(monitor_demo PRIVATE _POSIX_C_SOURCE=200809L)

set_target_properties(
    monitor_demo
    PROPERTIES C_STANDARD ${PARADIME_C_STANDARD}
               C_STANDARD_REQUIRED ON
               C_EXTENSIONS OFF)

paradime_apply_warnings(monitor_demo)
