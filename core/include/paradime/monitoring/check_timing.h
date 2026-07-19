#ifndef PARADIME_MONITORING_CHECK_TIMING_H
#define PARADIME_MONITORING_CHECK_TIMING_H

#include "paradime/hardware/tick.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Internal helper shared by the concrete checks: a condition must hold
 * continuously for trip_time_ticks before the check latches as tripped.
 * This header exists only so the checks can embed the type; applications
 * must not use it directly.
 */
typedef struct {
    uint32_t trip_time_ticks;
    const paradime_tick_t *tick_source;
    bool condition_active;
    uint32_t condition_start_count;
    bool tripped;
} paradime_check_timing_t;

void paradime_check_timing_init(paradime_check_timing_t *me, uint32_t trip_time_ticks,
                                const paradime_tick_t *tick_source);

void paradime_check_timing_update(paradime_check_timing_t *me, bool condition_now);

bool paradime_check_timing_is_tripped(const paradime_check_timing_t *me);

void paradime_check_timing_reset(paradime_check_timing_t *me);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_MONITORING_CHECK_TIMING_H */
