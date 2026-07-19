#ifndef PARADIME_MONITORING_MIN_CHECK_H
#define PARADIME_MONITORING_MIN_CHECK_H

#include "paradime/error.h"
#include "paradime/hardware/tick.h"
#include "paradime/monitoring/check.h"
#include "paradime/monitoring/check_timing.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Trips when the monitored value stays strictly below trip_level for
 * trip_time_ticks. */
typedef struct {
    int32_t trip_level;
    uint32_t trip_time_ticks;
    const int32_t *target;
    const paradime_tick_t *tick_source;
} paradime_min_check_config_t;

typedef struct {
    int32_t trip_level;             /* private */
    const int32_t *target;          /* private */
    paradime_check_timing_t timing; /* private */
} paradime_min_check_t;

paradime_error_t paradime_min_check_init(paradime_min_check_t *me,
                                         const paradime_min_check_config_t *config);

paradime_check_t paradime_min_check_as_check(paradime_min_check_t *me);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_MONITORING_MIN_CHECK_H */
