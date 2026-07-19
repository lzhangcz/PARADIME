#ifndef PARADIME_MONITORING_MAX_CHECK_H
#define PARADIME_MONITORING_MAX_CHECK_H

#include "paradime/error.h"
#include "paradime/hardware/tick.h"
#include "paradime/monitoring/check.h"
#include "paradime/monitoring/check_timing.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Trips when the monitored value stays strictly above trip_level for
 * trip_time_ticks. The target and tick_source pointers must outlive the
 * check. All fields of the check itself are private.
 */
typedef struct {
    int32_t trip_level;
    uint32_t trip_time_ticks; /* 0 trips on the first run with the condition */
    const int32_t *target;
    const paradime_tick_t *tick_source;
} paradime_max_check_config_t;

typedef struct {
    int32_t trip_level;             /* private */
    const int32_t *target;          /* private */
    paradime_check_timing_t timing; /* private */
} paradime_max_check_t;

paradime_error_t paradime_max_check_init(paradime_max_check_t *me,
                                         const paradime_max_check_config_t *config);

/* The generic check view of this max check. */
paradime_check_t paradime_max_check_as_check(paradime_max_check_t *me);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_MONITORING_MAX_CHECK_H */
