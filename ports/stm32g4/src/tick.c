#include "paradime_stm32g4/tick.h"

#include "paradime/assert.h"

#include "registers.h"

/*
 * Written only by the SysTick handler, read by anyone: an aligned 32-bit
 * access is a single load or store on this processor, so no locking is
 * needed around it.
 */
static volatile uint32_t tick_count;

void paradime_stm32g4_systick_handler(void);

void paradime_stm32g4_systick_handler(void)
{
    tick_count += 1U;
}

static uint32_t stm32g4_tick_get_count(void *context)
{
    (void)context;
    return tick_count;
}

static const paradime_tick_operations_t stm32g4_tick_operations = {&stm32g4_tick_get_count};

paradime_error_t paradime_stm32g4_tick_init(paradime_tick_t *tick)
{
    PARADIME_ASSERT(tick != NULL);

    STM32G4_SYSTICK_RVR = (STM32G4_RESET_CLOCK_HERTZ / 1000U) - 1U;
    STM32G4_SYSTICK_CVR = 0U;
    STM32G4_SYSTICK_CSR =
        STM32G4_SYSTICK_CSR_ENABLE | STM32G4_SYSTICK_CSR_TICKINT | STM32G4_SYSTICK_CSR_CLKSOURCE;

    tick->context = NULL;
    tick->operations = &stm32g4_tick_operations;
    return PARADIME_OK;
}
