#ifndef PARADIME_FREERTOS_TICK_H
#define PARADIME_FREERTOS_TICK_H

#include "paradime/error.h"
#include "paradime/hardware/tick.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * A paradime tick that reads the FreeRTOS tick count: one count per
 * millisecond, the same meaning as the bare-metal stm32g4 tick. Under
 * FreeRTOS the kernel owns SysTick, so this must be used instead of
 * paradime_stm32g4_tick_init.
 */
paradime_error_t paradime_freertos_tick_init(paradime_tick_t *tick);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_FREERTOS_TICK_H */
