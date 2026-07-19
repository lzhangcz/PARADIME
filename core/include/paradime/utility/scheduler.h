#ifndef PARADIME_UTILITY_SCHEDULER_H
#define PARADIME_UTILITY_SCHEDULER_H

#include "paradime/error.h"
#include "paradime/hardware/tick.h"
#include "paradime/types.h"
#include "paradime/utility/runnable.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Cooperative tick-driven scheduler. The caller provides the slot storage;
 * each added task runs once per period, first one period after it is added.
 * Call paradime_scheduler_run_pending from the main loop as often as
 * possible; each due task runs at most once per call, so tasks missed while
 * the loop was busy catch up over consecutive calls instead of bursting.
 *
 * A period must be between 1 and 0x7FFFFFFF ticks — half the counter
 * range — so the wrap-safe due check stays exact; larger values are
 * rejected as invalid arguments.
 *
 * Single-context use only; not interrupt-safe.
 */
typedef struct {
    paradime_runnable_t runnable; /* private */
    uint32_t period_ticks;        /* private */
    uint32_t next_due_count;      /* private */
    bool used;                    /* private */
} paradime_scheduler_slot_t;

typedef struct {
    const paradime_tick_t *tick_source; /* private */
    paradime_scheduler_slot_t *slots;   /* private */
    size_t slot_count;                  /* private */
} paradime_scheduler_t;

paradime_error_t paradime_scheduler_init(paradime_scheduler_t *me,
                                         const paradime_tick_t *tick_source,
                                         paradime_scheduler_slot_t *slots, size_t slot_count);

paradime_error_t paradime_scheduler_add(paradime_scheduler_t *me, paradime_runnable_t runnable,
                                        uint32_t period_ticks);

void paradime_scheduler_run_pending(paradime_scheduler_t *me);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_UTILITY_SCHEDULER_H */
