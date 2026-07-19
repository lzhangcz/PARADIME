#include "paradime/monitoring/max_check.h"

#include "paradime/assert.h"

static void max_check_run(void *context)
{
    paradime_max_check_t *me = (paradime_max_check_t *)context;
    paradime_check_timing_update(&me->timing, *me->target > me->trip_level);
}

static bool max_check_is_tripped(const void *context)
{
    const paradime_max_check_t *me = (const paradime_max_check_t *)context;
    return paradime_check_timing_is_tripped(&me->timing);
}

static void max_check_reset(void *context)
{
    paradime_max_check_t *me = (paradime_max_check_t *)context;
    paradime_check_timing_reset(&me->timing);
}

static const paradime_check_operations_t max_check_operations = {
    &max_check_run,
    &max_check_is_tripped,
    &max_check_reset,
};

paradime_error_t paradime_max_check_init(paradime_max_check_t *me,
                                         const paradime_max_check_config_t *config)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(config != NULL);
    PARADIME_ASSERT(config->target != NULL);
    PARADIME_ASSERT(config->tick_source != NULL);

    me->trip_level = config->trip_level;
    me->target = config->target;
    paradime_check_timing_init(&me->timing, config->trip_time_ticks, config->tick_source);
    return PARADIME_OK;
}

paradime_check_t paradime_max_check_as_check(paradime_max_check_t *me)
{
    PARADIME_ASSERT(me != NULL);

    paradime_check_t check = {me, &max_check_operations};
    return check;
}
