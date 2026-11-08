#include "paradime_freertos/tick.h"

#include "FreeRTOS.h"
#include "task.h"

#include "paradime/assert.h"
#include "paradime/types.h"

/* The paradime tick counts milliseconds. Reading the FreeRTOS tick count
 * directly is only correct when the kernel ticks at 1 kHz. */
PARADIME_STATIC_ASSERT(configTICK_RATE_HZ == 1000U, freertos_tick_rate_must_be_one_kilohertz);

static uint32_t freertos_tick_get_count(void *context)
{
    (void)context;
    return (uint32_t)xTaskGetTickCount();
}

static const paradime_tick_operations_t freertos_tick_operations = {&freertos_tick_get_count};

paradime_error_t paradime_freertos_tick_init(paradime_tick_t *tick)
{
    PARADIME_ASSERT(tick != NULL);

    tick->context = NULL;
    tick->operations = &freertos_tick_operations;
    return PARADIME_OK;
}
