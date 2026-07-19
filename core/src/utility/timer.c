#include "paradime/utility/timer.h"

#include "paradime/assert.h"

paradime_error_t paradime_elapsed_timer_init(paradime_elapsed_timer_t *me,
                                             const paradime_tick_t *tick_source)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(tick_source != NULL);

    me->tick_source = tick_source;
    me->start_count = paradime_tick_get_count(tick_source);
    return PARADIME_OK;
}

void paradime_elapsed_timer_restart(paradime_elapsed_timer_t *me)
{
    PARADIME_ASSERT(me != NULL);

    me->start_count = paradime_tick_get_count(me->tick_source);
}

uint32_t paradime_elapsed_timer_elapsed_ticks(const paradime_elapsed_timer_t *me)
{
    PARADIME_ASSERT(me != NULL);

    return paradime_tick_get_count(me->tick_source) - me->start_count;
}

paradime_error_t paradime_countdown_timer_init(paradime_countdown_timer_t *me,
                                               const paradime_tick_t *tick_source)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(tick_source != NULL);

    me->tick_source = tick_source;
    me->start_count = 0U;
    me->duration_ticks = 0U;
    me->running = false;
    return PARADIME_OK;
}

void paradime_countdown_timer_start(paradime_countdown_timer_t *me, uint32_t duration_ticks)
{
    PARADIME_ASSERT(me != NULL);

    me->start_count = paradime_tick_get_count(me->tick_source);
    me->duration_ticks = duration_ticks;
    me->running = true;
}

void paradime_countdown_timer_stop(paradime_countdown_timer_t *me)
{
    PARADIME_ASSERT(me != NULL);

    me->running = false;
}

bool paradime_countdown_timer_is_expired(const paradime_countdown_timer_t *me)
{
    PARADIME_ASSERT(me != NULL);

    if (!me->running) {
        return false;
    }
    return (paradime_tick_get_count(me->tick_source) - me->start_count) >= me->duration_ticks;
}

uint32_t paradime_countdown_timer_remaining_ticks(const paradime_countdown_timer_t *me)
{
    PARADIME_ASSERT(me != NULL);

    if (!me->running) {
        return 0U;
    }

    uint32_t elapsed = paradime_tick_get_count(me->tick_source) - me->start_count;
    return (elapsed >= me->duration_ticks) ? 0U : (me->duration_ticks - elapsed);
}
