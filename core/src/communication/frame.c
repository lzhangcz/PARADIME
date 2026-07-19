#include "paradime/communication/frame.h"

#include "paradime/assert.h"
#include "paradime/utility/crc.h"

paradime_error_t paradime_frame_encode(paradime_octet_t *payload, size_t payload_length,
                                       size_t payload_capacity, paradime_octet_t *output,
                                       size_t output_capacity, size_t *output_length)
{
    PARADIME_ASSERT((payload != NULL) || (payload_capacity == 0U));
    PARADIME_ASSERT(output != NULL);
    PARADIME_ASSERT(output_length != NULL);

    if (payload_capacity < (payload_length + 2U)) {
        return PARADIME_ERROR_FULL;
    }

    uint16_t crc = paradime_crc16_ccitt_compute(payload, payload_length);
    payload[payload_length] = (paradime_octet_t)((crc >> 8) & 0xFFU);
    payload[payload_length + 1U] = (paradime_octet_t)(crc & 0xFFU);

    size_t encoded_length = 0U;
    paradime_error_t error = paradime_cobs_encode(payload, payload_length + 2U, output,
                                                  output_capacity, &encoded_length);
    if (error != PARADIME_OK) {
        return error;
    }
    if (encoded_length >= output_capacity) {
        return PARADIME_ERROR_FULL;
    }
    output[encoded_length] = 0U;
    *output_length = encoded_length + 1U;
    return PARADIME_OK;
}

paradime_error_t paradime_frame_decoder_init(paradime_frame_decoder_t *me,
                                             paradime_octet_t *storage, size_t storage_length)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(storage != NULL);

    if (storage_length < 4U) {
        return PARADIME_ERROR_INVALID_ARGUMENT;
    }

    me->storage = storage;
    me->storage_length = storage_length;
    me->received_count = 0U;
    me->payload_length = 0U;
    me->overflowed = false;
    return PARADIME_OK;
}

paradime_frame_event_t paradime_frame_decoder_feed(paradime_frame_decoder_t *me,
                                                   paradime_octet_t octet)
{
    PARADIME_ASSERT(me != NULL);

    paradime_octet_t value = (paradime_octet_t)(octet & 0xFFU);
    if (value != 0U) {
        if (me->received_count >= me->storage_length) {
            me->overflowed = true;
        } else {
            me->storage[me->received_count] = value;
            me->received_count += 1U;
        }
        return PARADIME_FRAME_MORE;
    }

    /* Delimiter: the accumulated octets are one complete encoded frame. */
    bool overflowed = me->overflowed;
    size_t encoded_length = me->received_count;
    me->received_count = 0U;
    me->overflowed = false;
    me->payload_length = 0U;

    if (overflowed) {
        return PARADIME_FRAME_ERROR_OVERFLOW;
    }
    if (encoded_length == 0U) {
        return PARADIME_FRAME_MORE; /* idle delimiter between frames */
    }

    /* In-place decode is safe: the COBS write position never catches up
     * with the read position. */
    size_t decoded_length = 0U;
    if (paradime_cobs_decode(me->storage, encoded_length, me->storage, me->storage_length,
                             &decoded_length) != PARADIME_OK) {
        return PARADIME_FRAME_ERROR_MALFORMED;
    }
    if (decoded_length < 2U) {
        return PARADIME_FRAME_ERROR_MALFORMED;
    }

    size_t payload_length = decoded_length - 2U;
    uint16_t received_crc = (uint16_t)(((unsigned int)(me->storage[payload_length] & 0xFFU) << 8) |
                                       (unsigned int)(me->storage[payload_length + 1U] & 0xFFU));
    if (paradime_crc16_ccitt_compute(me->storage, payload_length) != received_crc) {
        return PARADIME_FRAME_ERROR_CRC;
    }

    me->payload_length = payload_length;
    return PARADIME_FRAME_READY;
}

const paradime_octet_t *paradime_frame_decoder_payload(const paradime_frame_decoder_t *me)
{
    PARADIME_ASSERT(me != NULL);

    return me->storage;
}

size_t paradime_frame_decoder_payload_length(const paradime_frame_decoder_t *me)
{
    PARADIME_ASSERT(me != NULL);

    return me->payload_length;
}
