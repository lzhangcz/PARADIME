#ifndef PARADIME_UTILITY_TIMER_H
#define PARADIME_UTILITY_TIMER_H

#include "paradime/error.h"
#include "paradime/hardware/tick.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Software timers over a tick source. All arithmetic is unsigned and exact
 * across the tick counter's 32-bit wrap, provided no single measurement
 * exceeds 0xFFFFFFFF ticks.
 */

/* Measures time since init or the last restart. */
typedef struct {
    const paradime_tick_t *tick_source; /* private */
    uint32_t start_count;               /* private */
} paradime_elapsed_timer_t;

paradime_error_t paradime_elapsed_timer_init(paradime_elapsed_timer_t *me,
                                             const paradime_tick_t *tick_source);

void paradime_elapsed_timer_restart(paradime_elapsed_timer_t *me);

uint32_t paradime_elapsed_timer_elapsed_ticks(const paradime_elapsed_timer_t *me);

/* Expires a fixed number of ticks after start. A timer that was never
 * started, or was stopped, never expires and reports zero remaining. */
typedef struct {
    const paradime_tick_t *tick_source; /* private */
    uint32_t start_count;               /* private */
    uint32_t duration_ticks;            /* private */
    bool running;                       /* private */
} paradime_countdown_timer_t;

paradime_error_t paradime_countdown_timer_init(paradime_countdown_timer_t *me,
                                               const paradime_tick_t *tick_source);

void paradime_countdown_timer_start(paradime_countdown_timer_t *me, uint32_t duration_ticks);

void paradime_countdown_timer_stop(paradime_countdown_timer_t *me);

bool paradime_countdown_timer_is_expired(const paradime_countdown_timer_t *me);

uint32_t paradime_countdown_timer_remaining_ticks(const paradime_countdown_timer_t *me);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_UTILITY_TIMER_H */
