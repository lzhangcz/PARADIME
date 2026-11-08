#include "paradime_zephyr/mutex.h"

#include "paradime/assert.h"

static paradime_error_t zephyr_mutex_lock(void *context)
{
    paradime_zephyr_mutex_t *me = (paradime_zephyr_mutex_t *)context;
    return (k_mutex_lock(&me->kernel_mutex, K_FOREVER) == 0) ? PARADIME_OK : PARADIME_ERROR_TIMEOUT;
}

static paradime_error_t zephyr_mutex_unlock(void *context)
{
    paradime_zephyr_mutex_t *me = (paradime_zephyr_mutex_t *)context;
    /* -EPERM: the calling thread does not own the mutex. -EINVAL: it is
     * not locked at all. Both are misuse of the mutex. */
    return (k_mutex_unlock(&me->kernel_mutex) == 0) ? PARADIME_OK : PARADIME_ERROR_STATE;
}

static const paradime_mutex_operations_t zephyr_mutex_operations = {
    &zephyr_mutex_lock,
    &zephyr_mutex_unlock,
};

paradime_error_t paradime_zephyr_mutex_init(paradime_zephyr_mutex_t *me, paradime_mutex_t *mutex)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(mutex != NULL);

    if (k_mutex_init(&me->kernel_mutex) != 0) {
        return PARADIME_ERROR_INVALID_ARGUMENT;
    }

    mutex->context = me;
    mutex->operations = &zephyr_mutex_operations;
    return PARADIME_OK;
}
