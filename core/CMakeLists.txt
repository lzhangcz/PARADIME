add_library(paradime_core STATIC src/assert.c src/portability.c src/os/critical_section.c src/os/mutex_void.c src/monitoring/check_timing.c src/monitoring/max_check.c src/monitoring/min_check.c src/monitoring/band_check.c src/monitoring/check_group.c src/state_machine/state_machine.c src/utility/crc.c src/utility/list.c src/utility/ring_buffer.c src/utility/timer.c src/utility/scheduler.c src/communication/cobs.c src/communication/frame.c)
add_library(paradime::core ALIAS paradime_core)

target_include_directories(paradime_core PUBLIC include)

set_target_properties(
    paradime_core
    PROPERTIES C_STANDARD 11
               C_STANDARD_REQUIRED ON
               C_EXTENSIONS OFF)

paradime_apply_warnings(paradime_core)
