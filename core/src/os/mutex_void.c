#include "paradime/os/mutex.h"

#include "paradime/assert.h"

#include <stddef.h>

static paradime_error_t void_lock(void *context)
{
    (void)context;
    return PARADIME_OK;
}

static paradime_error_t void_unlock(void *context)
{
    (void)context;
    return PARADIME_OK;
}

static const paradime_mutex_operations_t void_operations = {&void_lock, &void_unlock};

paradime_error_t paradime_mutex_init_void(paradime_mutex_t *me)
{
    PARADIME_ASSERT(me != NULL);

    me->context = NULL;
    me->operations = &void_operations;
    return PARADIME_OK;
}
