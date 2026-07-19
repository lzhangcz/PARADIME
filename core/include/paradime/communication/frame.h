#ifndef PARADIME_COMMUNICATION_FRAME_H
#define PARADIME_COMMUNICATION_FRAME_H

#include "paradime/communication/cobs.h"
#include "paradime/error.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Framed transport: COBS(payload || crc16) || 0x00. The CRC-16/CCITT-FALSE
 * of the payload is appended big-endian (high octet first) before COBS
 * encoding; a single 0x00 delimits frames on the wire. Used by the hardware
 * test shell and the future bootloader protocol.
 */
#define PARADIME_FRAME_ENCODED_BOUND(payload_length)                                               \
    (PARADIME_COBS_ENCODED_BOUND((payload_length) + 2U) + 1U)

/*
 * Encode one frame. The two CRC octets are appended into the payload buffer
 * itself, so payload_capacity must be at least payload_length + 2 (returns
 * PARADIME_ERROR_FULL otherwise, or when output is too small).
 */
paradime_error_t paradime_frame_encode(paradime_octet_t *payload, size_t payload_length,
                                       size_t payload_capacity, paradime_octet_t *output,
                                       size_t output_capacity, size_t *output_length);

typedef enum {
    PARADIME_FRAME_MORE = 0,        /* octet consumed; no complete frame yet */
    PARADIME_FRAME_READY,           /* a valid frame is available */
    PARADIME_FRAME_ERROR_CRC,       /* complete frame, checksum mismatch */
    PARADIME_FRAME_ERROR_MALFORMED, /* invalid encoding or too short */
    PARADIME_FRAME_ERROR_OVERFLOW   /* frame exceeded the storage; discarded */
} paradime_frame_event_t;

/*
 * Streaming decoder over caller-provided storage. Feed received octets one
 * at a time; every 0x00 completes a frame. After PARADIME_FRAME_READY the
 * decoded payload is available via the accessors until the next feed. After
 * any event the decoder is rearmed for the next frame.
 */
typedef struct {
    paradime_octet_t *storage; /* private */
    size_t storage_length;     /* private */
    size_t received_count;     /* private */
    size_t payload_length;     /* private */
    bool overflowed;           /* private */
} paradime_frame_decoder_t;

/* storage_length must be at least 4 (the smallest complete frame body). */
paradime_error_t paradime_frame_decoder_init(paradime_frame_decoder_t *me,
                                             paradime_octet_t *storage, size_t storage_length);

paradime_frame_event_t paradime_frame_decoder_feed(paradime_frame_decoder_t *me,
                                                   paradime_octet_t octet);

/* Valid only after PARADIME_FRAME_READY, until the next feed. */
const paradime_octet_t *paradime_frame_decoder_payload(const paradime_frame_decoder_t *me);

size_t paradime_frame_decoder_payload_length(const paradime_frame_decoder_t *me);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_COMMUNICATION_FRAME_H */
