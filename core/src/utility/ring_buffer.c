#include "paradime/utility/ring_buffer.h"

#include "paradime/assert.h"

paradime_error_t paradime_ring_buffer_init(paradime_ring_buffer_t *me, paradime_octet_t *storage,
                                           size_t storage_length)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(storage != NULL);

    if (storage_length < 2U) {
        return PARADIME_ERROR_INVALID_ARGUMENT;
    }

    me->storage = storage;
    me->storage_length = storage_length;
    me->read_index = 0U;
    me->write_index = 0U;
    return PARADIME_OK;
}

size_t paradime_ring_buffer_count(const paradime_ring_buffer_t *me)
{
    PARADIME_ASSERT(me != NULL);

    size_t write_index = me->write_index;
    size_t read_index = me->read_index;
    return (write_index + me->storage_length - read_index) % me->storage_length;
}

size_t paradime_ring_buffer_capacity(const paradime_ring_buffer_t *me)
{
    PARADIME_ASSERT(me != NULL);

    return me->storage_length - 1U;
}

bool paradime_ring_buffer_is_empty(const paradime_ring_buffer_t *me)
{
    return paradime_ring_buffer_count(me) == 0U;
}

bool paradime_ring_buffer_is_full(const paradime_ring_buffer_t *me)
{
    return paradime_ring_buffer_count(me) == paradime_ring_buffer_capacity(me);
}

void paradime_ring_buffer_clear(paradime_ring_buffer_t *me)
{
    PARADIME_ASSERT(me != NULL);

    me->read_index = 0U;
    me->write_index = 0U;
}
