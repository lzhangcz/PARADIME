#include "paradime_posix/tick.h"

#include "paradime/assert.h"

#include <time.h>

static uint32_t posix_tick_get_count(void *context)
{
    (void)context;
    struct timespec now;
    (void)clock_gettime(CLOCK_MONOTONIC, &now);
    uint64_t milliseconds = ((uint64_t)now.tv_sec * 1000U) + ((uint64_t)now.tv_nsec / 1000000U);
    return (uint32_t)(milliseconds & 0xFFFFFFFFU);
}

static const paradime_tick_operations_t posix_tick_operations = {&posix_tick_get_count};

paradime_error_t paradime_posix_tick_init(paradime_tick_t *tick)
{
    PARADIME_ASSERT(tick != NULL);

    tick->context = NULL;
    tick->operations = &posix_tick_operations;
    return PARADIME_OK;
}
