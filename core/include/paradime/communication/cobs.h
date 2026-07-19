#ifndef PARADIME_COMMUNICATION_COBS_H
#define PARADIME_COMMUNICATION_COBS_H

#include "paradime/error.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Consistent Overhead Byte Stuffing (COBS): reversibly removes every 0x00
 * from a data stream so 0x00 can delimit frames. Encoded output is at most
 * one octet longer per 254 input octets, plus one.
 */
#define PARADIME_COBS_ENCODED_BOUND(length) ((length) + ((length) / 254U) + 1U)

/*
 * Encode input into output. The encoded form never contains 0x00. Returns
 * PARADIME_ERROR_FULL when output_capacity is too small. Empty input
 * encodes to the single octet 0x01.
 */
paradime_error_t paradime_cobs_encode(const paradime_octet_t *input, size_t input_length,
                                      paradime_octet_t *output, size_t output_capacity,
                                      size_t *output_length);

/*
 * Decode COBS-encoded input into output. Returns
 * PARADIME_ERROR_INVALID_ARGUMENT for malformed input (a zero octet inside
 * the encoded data, or a block code that runs past the end) and
 * PARADIME_ERROR_FULL when output_capacity is too small. Decoding in place
 * (output == input) is supported: the write position never catches up with
 * the read position because every block is preceded by its code octet.
 */
paradime_error_t paradime_cobs_decode(const paradime_octet_t *input, size_t input_length,
                                      paradime_octet_t *output, size_t output_capacity,
                                      size_t *output_length);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_COMMUNICATION_COBS_H */
