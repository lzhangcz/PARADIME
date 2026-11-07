#ifndef PARADIME_PORTABILITY_H
#define PARADIME_PORTABILITY_H

#include <stdint.h>

#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * The portability contract.
 *
 * PARADIME claims to run unchanged on a machine where CHAR_BIT is 16 (TI
 * C2000). Every property these assertions check is already guaranteed by
 * conforming ISO C11 for any target that has the types involved, so none of
 * them can fail on a conforming compiler; they are not a target-conformance
 * check. What they do guard is the typedef choice in types.h: change
 * paradime_octet_t to a signed type, or to something wider than one octet,
 * and the corresponding assertion below fails to compile immediately
 * instead of the code silently producing wrong checksums or byte-stuffing
 * output later. Every toolchain that builds paradime_core compiles this
 * header, so that regression guard runs on the host, on arm-none-eabi, and
 * on the C2000 alike.
 *
 * These are compile-time checks only. They cannot verify the run-time
 * invariant that octets taken off a wire stay masked to 0xFF; that is
 * enforced by the & 0xFFU masks in crc.c, cobs.c, and frame.c, and is
 * proven on real silicon by the hardware-in-the-loop suite.
 */

/*
 * Core never assumes an octet is exactly 8 bits (CHAR_BIT is 16 on the
 * C2000). It does assume octet values are unsigned, because the consistent
 * overhead byte stuffing encoder and both checksums shift and mask them; a
 * signed paradime_octet_t would change the results of those operations.
 *
 * There is deliberately no assertion on CHAR_BIT itself: ISO C11 5.2.4.2.1
 * already guarantees CHAR_BIT >= 8 for every conforming implementation, so
 * such an assertion could never fail on a conforming target, and unlike the
 * assertions below there is no typedef in this codebase whose accidental
 * change it would catch either. It would guard nothing. Do not add one
 * back.
 */
PARADIME_STATIC_ASSERT((paradime_octet_t)-1 > 0, octet_type_is_unsigned);

/*
 * One octet occupies exactly one addressable unit. Every buffer-length
 * calculation in core counts elements rather than bits and depends on this.
 */
PARADIME_STATIC_ASSERT(sizeof(paradime_octet_t) == 1, octet_is_one_addressable_unit);

/*
 * An octet round-trips its maximum value unchanged, so it can represent 0
 * through 255. The consistent overhead byte stuffing encoder and both
 * checksums depend on this.
 */
PARADIME_STATIC_ASSERT((paradime_octet_t)0xFF == 0xFF, octet_round_trips_maximum_value);

/*
 * UINT16_MAX and UINT32_MAX are only defined when uint16_t and uint32_t
 * exist. Those exact-width types are optional in C11 (7.20.1.1) and are absent on a
 * target whose CHAR_BIT does not divide 16 and 32 evenly (for example
 * CHAR_BIT 9 or 24). Check for them explicitly so a target that lacks them
 * fails here with a portability message instead of on an undeclared
 * identifier further down.
 */
#if !defined(UINT16_MAX) || !defined(UINT32_MAX)
#error "PARADIME requires the exact-width types uint16_t and uint32_t"
#endif

/*
 * The checksum arithmetic is exactly as wide as the published test vectors
 * assume. A wider type would change the results of the shift-and-mask loops
 * in crc.c.
 */
PARADIME_STATIC_ASSERT(UINT16_MAX == 0xFFFFU, unsigned_16_bit_type_is_exactly_16_bits);
PARADIME_STATIC_ASSERT(UINT32_MAX == 0xFFFFFFFFUL, unsigned_32_bit_type_is_exactly_32_bits);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_PORTABILITY_H */
