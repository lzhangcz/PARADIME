#ifndef PARADIME_OS_MUTEX_H
#define PARADIME_OS_MUTEX_H

#include <stddef.h>

#include "paradime/assert.h"
#include "paradime/error.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Mutual-exclusion interface. Bare-metal single-context builds use the void
 * implementation below; an operating-system port provides a real one.
 *
 * Contract, the same for every port:
 *   - A paradime mutex is not recursive: the holder must not lock it again
 *     before unlocking it. (Some ports' underlying mutexes allow it and
 *     some deadlock, so code that relies on either is not portable.)
 *   - Only the holder may unlock it. Unlocking a mutex that nobody holds
 *     returns an error on every port; unlocking one that another task
 *     holds is a contract violation that a port may assert on.
 */
typedef struct {
    paradime_error_t (*lock)(void *context);
    paradime_error_t (*unlock)(void *context);
} paradime_mutex_operations_t;

typedef struct {
    void *context;
    const paradime_mutex_operations_t *operations;
} paradime_mutex_t;

static inline paradime_error_t paradime_mutex_lock(paradime_mutex_t *mutex)
{
    PARADIME_ASSERT(mutex != NULL);
    PARADIME_ASSERT(mutex->operations != NULL);

    return mutex->operations->lock(mutex->context);
}

static inline paradime_error_t paradime_mutex_unlock(paradime_mutex_t *mutex)
{
    PARADIME_ASSERT(mutex != NULL);
    PARADIME_ASSERT(mutex->operations != NULL);

    return mutex->operations->unlock(mutex->context);
}

/*
 * Void mutex: lock and unlock always succeed and do nothing. The correct
 * choice when there is exactly one execution context.
 */
paradime_error_t paradime_mutex_init_void(paradime_mutex_t *me);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_OS_MUTEX_H */
