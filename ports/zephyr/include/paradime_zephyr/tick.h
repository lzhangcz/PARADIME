#ifndef PARADIME_ZEPHYR_TICK_H
#define PARADIME_ZEPHYR_TICK_H

#include "paradime/error.h"
#include "paradime/hardware/tick.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * A paradime tick that reads Zephyr's uptime in milliseconds
 * (k_uptime_get_32), the same meaning as the bare-metal stm32g4 tick and
 * the FreeRTOS port's tick. It is independent of the kernel tick rate
 * (CONFIG_SYS_CLOCK_TICKS_PER_SEC), because Zephyr converts ticks to
 * milliseconds itself.
 */
paradime_error_t paradime_zephyr_tick_init(paradime_tick_t *tick);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_ZEPHYR_TICK_H */
