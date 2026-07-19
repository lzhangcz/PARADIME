#include "paradime/monitoring/check_timing.h"

#include "paradime/assert.h"

void paradime_check_timing_init(paradime_check_timing_t *me, uint32_t trip_time_ticks,
                                const paradime_tick_t *tick_source)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(tick_source != NULL);

    me->trip_time_ticks = trip_time_ticks;
    me->tick_source = tick_source;
    me->condition_active = false;
    me->condition_start_count = 0U;
    me->tripped = false;
}

void paradime_check_timing_update(paradime_check_timing_t *me, bool condition_now)
{
    PARADIME_ASSERT(me != NULL);

    if (me->tripped) {
        return; /* latched until reset */
    }

    if (!condition_now) {
        me->condition_active = false;
        return;
    }

    uint32_t now = paradime_tick_get_count(me->tick_source);
    if (!me->condition_active) {
        me->condition_active = true;
        me->condition_start_count = now;
    }
    if ((now - me->condition_start_count) >= me->trip_time_ticks) {
        me->tripped = true;
    }
}

bool paradime_check_timing_is_tripped(const paradime_check_timing_t *me)
{
    PARADIME_ASSERT(me != NULL);

    return me->tripped;
}

void paradime_check_timing_reset(paradime_check_timing_t *me)
{
    PARADIME_ASSERT(me != NULL);

    me->condition_active = false;
    me->tripped = false;
}
