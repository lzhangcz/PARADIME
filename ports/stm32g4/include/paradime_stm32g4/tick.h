#ifndef PARADIME_STM32G4_TICK_H
#define PARADIME_STM32G4_TICK_H

#include "paradime/error.h"
#include "paradime/hardware/tick.h"

#ifdef __cplusplus
extern "C" {
#endif

/* One-millisecond tick from SysTick over the 16 MHz reset clock. */
paradime_error_t paradime_stm32g4_tick_init(paradime_tick_t *tick);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_STM32G4_TICK_H */
