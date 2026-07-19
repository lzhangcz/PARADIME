#include "paradime/communication/cobs.h"

#include "paradime/assert.h"

paradime_error_t paradime_cobs_encode(const paradime_octet_t *input, size_t input_length,
                                      paradime_octet_t *output, size_t output_capacity,
                                      size_t *output_length)
{
    PARADIME_ASSERT((input != NULL) || (input_length == 0U));
    PARADIME_ASSERT(output != NULL);
    PARADIME_ASSERT(output_length != NULL);

    if (output_capacity < 1U) {
        return PARADIME_ERROR_FULL;
    }

    size_t code_index = 0U;  /* where the current block's code octet goes */
    size_t write_index = 1U; /* first data position after the reserved code */
    paradime_octet_t code = 1U;

    for (size_t read_index = 0U; read_index < input_length; ++read_index) {
        paradime_octet_t value = (paradime_octet_t)(input[read_index] & 0xFFU);
        if (value == 0U) {
            output[code_index] = code;
            code_index = write_index;
            if (write_index >= output_capacity) {
                return PARADIME_ERROR_FULL;
            }
            write_index += 1U;
            code = 1U;
        } else {
            if (write_index >= output_capacity) {
                return PARADIME_ERROR_FULL;
            }
            output[write_index] = value;
            write_index += 1U;
            code = (paradime_octet_t)(code + 1U);
            /* A block holds at most 254 data octets. Open a new block only
             * when more input follows, so a full block at the end of input
             * encodes canonically without a trailing empty block. */
            if ((code == 0xFFU) && ((read_index + 1U) < input_length)) {
                output[code_index] = code;
                code_index = write_index;
                if (write_index >= output_capacity) {
                    return PARADIME_ERROR_FULL;
                }
                write_index += 1U;
                code = 1U;
            }
        }
    }

    output[code_index] = code;
    *output_length = write_index;
    return PARADIME_OK;
}

paradime_error_t paradime_cobs_decode(const paradime_octet_t *input, size_t input_length,
                                      paradime_octet_t *output, size_t output_capacity,
                                      size_t *output_length)
{
    PARADIME_ASSERT((input != NULL) || (input_length == 0U));
    PARADIME_ASSERT(output != NULL);
    PARADIME_ASSERT(output_length != NULL);

    size_t read_index = 0U;
    size_t write_index = 0U;

    while (read_index < input_length) {
        paradime_octet_t code = (paradime_octet_t)(input[read_index] & 0xFFU);
        if (code == 0U) {
            return PARADIME_ERROR_INVALID_ARGUMENT;
        }
        read_index += 1U;
        if ((size_t)(code - 1U) > (input_length - read_index)) {
            return PARADIME_ERROR_INVALID_ARGUMENT;
        }
        for (paradime_octet_t step = 1U; step < code; ++step) {
            paradime_octet_t value = (paradime_octet_t)(input[read_index] & 0xFFU);
            read_index += 1U;
            if (value == 0U) {
                return PARADIME_ERROR_INVALID_ARGUMENT;
            }
            if (write_index >= output_capacity) {
                return PARADIME_ERROR_FULL;
            }
            output[write_index] = value;
            write_index += 1U;
        }
        if ((code != 0xFFU) && (read_index < input_length)) {
            if (write_index >= output_capacity) {
                return PARADIME_ERROR_FULL;
            }
            output[write_index] = 0U;
            write_index += 1U;
        }
    }

    *output_length = write_index;
    return PARADIME_OK;
}
