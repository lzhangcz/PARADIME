#ifndef PARADIME_UTILITY_RING_BUFFER_H
#define PARADIME_UTILITY_RING_BUFFER_H

#include "paradime/error.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Fixed-capacity first-in/first-out buffer of octets over caller-provided
 * storage. One storage element is kept unused to distinguish full from
 * empty, so usable capacity is storage_length - 1.
 *
 * Concurrency: one producer calling write and one consumer calling read may
 * run without locking (e.g. interrupt + main loop) on targets where size_t
 * loads and stores are single accesses; only the producer writes
 * write_index and only the consumer writes read_index. Any other sharing
 * needs a critical section around calls. The data storage is accessed
 * through a volatile-qualified pointer so that stores to the storage
 * elements and the volatile index publish cannot be reordered by the
 * compiler; this ordering guarantee is what makes the interrupt plus
 * main-loop usage pattern above safe on single-core targets.
 */
typedef struct {
    volatile paradime_octet_t *storage; /* private */
    size_t storage_length;              /* private */
    volatile size_t read_index;         /* private */
    volatile size_t write_index;        /* private */
} paradime_ring_buffer_t;

/*
 * Initialize over caller-provided storage. storage_length is the array
 * element count and must be at least 2 (usable capacity is
 * storage_length - 1). Returns PARADIME_ERROR_INVALID_ARGUMENT when the
 * storage is too small.
 */
paradime_error_t paradime_ring_buffer_init(paradime_ring_buffer_t *me, paradime_octet_t *storage,
                                           size_t storage_length);

/* Append one octet. Returns PARADIME_ERROR_FULL when no space is left. */
paradime_error_t paradime_ring_buffer_write(paradime_ring_buffer_t *me, paradime_octet_t value);

/* Remove the oldest octet into *value. Returns PARADIME_ERROR_EMPTY when
 * nothing is stored. */
paradime_error_t paradime_ring_buffer_read(paradime_ring_buffer_t *me, paradime_octet_t *value);

/* Number of octets currently stored. */
size_t paradime_ring_buffer_count(const paradime_ring_buffer_t *me);

/* Maximum number of octets the buffer can hold (storage_length - 1). */
size_t paradime_ring_buffer_capacity(const paradime_ring_buffer_t *me);

bool paradime_ring_buffer_is_empty(const paradime_ring_buffer_t *me);

bool paradime_ring_buffer_is_full(const paradime_ring_buffer_t *me);

/* Discard all stored octets. Not safe against a concurrent producer or
 * consumer; call from one context only. */
void paradime_ring_buffer_clear(paradime_ring_buffer_t *me);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_UTILITY_RING_BUFFER_H */
