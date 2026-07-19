#ifndef PARADIME_MONITORING_CHECK_H
#define PARADIME_MONITORING_CHECK_H

#include "paradime/assert.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * The interface every monitoring check exposes. run samples the monitored
 * value and advances the trip timing; is_tripped reports the latched trip
 * state; reset rearms a tripped check. Concrete checks provide a
 * paradime_x_check_as_check function that returns this view of themselves.
 */
typedef struct {
    void (*run)(void *context);
    bool (*is_tripped)(const void *context);
    void (*reset)(void *context);
} paradime_check_operations_t;

typedef struct {
    void *context;
    const paradime_check_operations_t *operations;
} paradime_check_t;

static inline void paradime_check_run(const paradime_check_t *check)
{
    PARADIME_ASSERT(check != NULL);
    PARADIME_ASSERT(check->operations != NULL);

    check->operations->run(check->context);
}

static inline bool paradime_check_is_tripped(const paradime_check_t *check)
{
    PARADIME_ASSERT(check != NULL);
    PARADIME_ASSERT(check->operations != NULL);

    return check->operations->is_tripped(check->context);
}

static inline void paradime_check_reset(const paradime_check_t *check)
{
    PARADIME_ASSERT(check != NULL);
    PARADIME_ASSERT(check->operations != NULL);

    check->operations->reset(check->context);
}

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_MONITORING_CHECK_H */
