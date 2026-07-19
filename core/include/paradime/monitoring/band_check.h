#ifndef PARADIME_MONITORING_BAND_CHECK_H
#define PARADIME_MONITORING_BAND_CHECK_H

#include "paradime/error.h"
#include "paradime/hardware/tick.h"
#include "paradime/monitoring/check.h"
#include "paradime/monitoring/check_timing.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Trips when the monitored value leaves the closed band
 * [low_level, high_level] for trip_time_ticks. Values equal to either
 * boundary are inside the band. */
typedef struct {
    int32_t low_level;
    int32_t high_level;
    uint32_t trip_time_ticks;
    const int32_t *target;
    const paradime_tick_t *tick_source;
} paradime_band_check_config_t;

typedef struct {
    int32_t low_level;              /* private */
    int32_t high_level;             /* private */
    const int32_t *target;          /* private */
    paradime_check_timing_t timing; /* private */
} paradime_band_check_t;

paradime_error_t paradime_band_check_init(paradime_band_check_t *me,
                                          const paradime_band_check_config_t *config);

paradime_check_t paradime_band_check_as_check(paradime_band_check_t *me);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_MONITORING_BAND_CHECK_H */
