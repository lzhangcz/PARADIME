#include "paradime/monitoring/band_check.h"

#include "paradime/assert.h"

static void band_check_run(void *context)
{
    paradime_band_check_t *me = (paradime_band_check_t *)context;
    int32_t value = *me->target;
    paradime_check_timing_update(&me->timing, (value < me->low_level) || (value > me->high_level));
}

static bool band_check_is_tripped(const void *context)
{
    const paradime_band_check_t *me = (const paradime_band_check_t *)context;
    return paradime_check_timing_is_tripped(&me->timing);
}

static void band_check_reset(void *context)
{
    paradime_band_check_t *me = (paradime_band_check_t *)context;
    paradime_check_timing_reset(&me->timing);
}

static const paradime_check_operations_t band_check_operations = {
    &band_check_run,
    &band_check_is_tripped,
    &band_check_reset,
};

paradime_error_t paradime_band_check_init(paradime_band_check_t *me,
                                          const paradime_band_check_config_t *config)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(config != NULL);
    PARADIME_ASSERT(config->target != NULL);
    PARADIME_ASSERT(config->tick_source != NULL);

    if (config->low_level > config->high_level) {
        return PARADIME_ERROR_INVALID_ARGUMENT;
    }

    me->low_level = config->low_level;
    me->high_level = config->high_level;
    me->target = config->target;
    paradime_check_timing_init(&me->timing, config->trip_time_ticks, config->tick_source);
    return PARADIME_OK;
}

paradime_check_t paradime_band_check_as_check(paradime_band_check_t *me)
{
    PARADIME_ASSERT(me != NULL);

    paradime_check_t check = {me, &band_check_operations};
    return check;
}
