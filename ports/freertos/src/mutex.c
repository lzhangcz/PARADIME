#include "paradime_freertos/mutex.h"

#include "paradime/assert.h"

static paradime_error_t freertos_mutex_lock(void *context)
{
    paradime_freertos_mutex_t *me = (paradime_freertos_mutex_t *)context;
    return (xSemaphoreTake(me->handle, portMAX_DELAY) == pdTRUE) ? PARADIME_OK
                                                                 : PARADIME_ERROR_TIMEOUT;
}

static paradime_error_t freertos_mutex_unlock(void *context)
{
    paradime_freertos_mutex_t *me = (paradime_freertos_mutex_t *)context;
    return (xSemaphoreGive(me->handle) == pdTRUE) ? PARADIME_OK : PARADIME_ERROR_STATE;
}

static const paradime_mutex_operations_t freertos_mutex_operations = {
    &freertos_mutex_lock,
    &freertos_mutex_unlock,
};

paradime_error_t paradime_freertos_mutex_init(paradime_freertos_mutex_t *me,
                                              paradime_mutex_t *mutex)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(mutex != NULL);

    /* The ...Static variant takes caller-provided storage instead of
     * allocating from a FreeRTOS heap. */
    me->handle = xSemaphoreCreateMutexStatic(&me->storage);
    if (me->handle == NULL) {
        return PARADIME_ERROR_INVALID_ARGUMENT;
    }

    mutex->context = me;
    mutex->operations = &freertos_mutex_operations;
    return PARADIME_OK;
}
