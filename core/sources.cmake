# The core source list, shared by core/CMakeLists.txt and the Zephyr module
# build (zephyr/CMakeLists.txt), so the two can never drift apart. Paths are
# relative to core/.
#
# PARADIME_CORE_DEFAULT_SEAM_SOURCES are the default definitions of the
# functions a platform may replace: paradime_assert_fail, and the critical
# section. The CMake build compiles them into the core archive, where a
# firmware's own definitions win; the Zephyr module leaves them out and
# compiles the Zephyr port's versions instead.
set(PARADIME_CORE_SOURCES
    src/portability.c
    src/os/mutex_void.c
    src/monitoring/check_timing.c
    src/monitoring/max_check.c
    src/monitoring/min_check.c
    src/monitoring/band_check.c
    src/monitoring/check_group.c
    src/state_machine/state_machine.c
    src/utility/crc.c
    src/utility/list.c
    src/utility/ring_buffer.c
    src/utility/timer.c
    src/utility/scheduler.c
    src/communication/cobs.c
    src/communication/frame.c)

set(PARADIME_CORE_DEFAULT_SEAM_SOURCES src/assert.c src/os/critical_section.c)
