#include "paradime/utility/scheduler.h"

#include "paradime/assert.h"

paradime_error_t paradime_scheduler_init(paradime_scheduler_t *me,
                                         const paradime_tick_t *tick_source,
                                         paradime_scheduler_slot_t *slots, size_t slot_count)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(tick_source != NULL);
    PARADIME_ASSERT(slots != NULL);

    if (slot_count == 0U) {
        return PARADIME_ERROR_INVALID_ARGUMENT;
    }

    me->tick_source = tick_source;
    me->slots = slots;
    me->slot_count = slot_count;
    for (size_t index = 0U; index < slot_count; ++index) {
        me->slots[index].used = false;
    }
    return PARADIME_OK;
}

paradime_error_t paradime_scheduler_add(paradime_scheduler_t *me, paradime_runnable_t runnable,
                                        uint32_t period_ticks)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(runnable.run != NULL);

    if ((period_ticks == 0U) || (period_ticks > 0x7FFFFFFFU)) {
        return PARADIME_ERROR_INVALID_ARGUMENT;
    }

    for (size_t index = 0U; index < me->slot_count; ++index) {
        paradime_scheduler_slot_t *slot = &me->slots[index];
        if (!slot->used) {
            slot->runnable = runnable;
            slot->period_ticks = period_ticks;
            slot->next_due_count = paradime_tick_get_count(me->tick_source) + period_ticks;
            slot->used = true;
            return PARADIME_OK;
        }
    }
    return PARADIME_ERROR_FULL;
}

void paradime_scheduler_run_pending(paradime_scheduler_t *me)
{
    PARADIME_ASSERT(me != NULL);

    uint32_t now = paradime_tick_get_count(me->tick_source);
    for (size_t index = 0U; index < me->slot_count; ++index) {
        paradime_scheduler_slot_t *slot = &me->slots[index];
        /* Due when now is at or past next_due_count, computed in wrap-safe
         * unsigned arithmetic: the difference stays below half the counter
         * range for any task that is at most 2^31 ticks overdue. */
        if (slot->used && ((now - slot->next_due_count) < 0x80000000UL)) {
            slot->next_due_count += slot->period_ticks;
            paradime_runnable_run(&slot->runnable);
        }
    }
}
