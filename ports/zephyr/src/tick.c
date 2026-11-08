#include "paradime_zephyr/tick.h"

#include <zephyr/kernel.h>

#include "paradime/assert.h"

static uint32_t zephyr_tick_get_count(void *context)
{
    (void)context;
    return k_uptime_get_32();
}

static const paradime_tick_operations_t zephyr_tick_operations = {&zephyr_tick_get_count};

paradime_error_t paradime_zephyr_tick_init(paradime_tick_t *tick)
{
    PARADIME_ASSERT(tick != NULL);

    tick->context = NULL;
    tick->operations = &zephyr_tick_operations;
    return PARADIME_OK;
}
