#ifndef PARADIME_UTILITY_CRC_H
#define PARADIME_UTILITY_CRC_H

#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Cyclic redundancy checks, bitwise (no lookup tables — smallest flash
 * footprint; a table-driven variant can be added if profiling ever demands
 * it). Both operate on octets: each array element carries one octet with a
 * value no greater than 0xFF, whatever the platform's char width.
 *
 * CRC-16/CCITT-FALSE: polynomial 0x1021, initial value 0xFFFF, no
 * reflection, no final exclusive-or. Check value for "123456789" is 0x29B1.
 *
 * CRC-32 (ISO-HDLC, as used by Ethernet and zlib): reflected polynomial
 * 0xEDB88320, initial value 0xFFFFFFFF, final exclusive-or 0xFFFFFFFF.
 * Check value for "123456789" is 0xCBF43926.
 */

#define PARADIME_CRC16_CCITT_INITIAL 0xFFFFU

/* Streaming: start from PARADIME_CRC16_CCITT_INITIAL, feed chunks in order.
 * The running value after the last chunk is the checksum. */
uint16_t paradime_crc16_ccitt_update(uint16_t crc, const paradime_octet_t *data, size_t length);

uint16_t paradime_crc16_ccitt_compute(const paradime_octet_t *data, size_t length);

#define PARADIME_CRC32_INITIAL ((uint32_t)0xFFFFFFFFUL)

/* Streaming raw state: start from PARADIME_CRC32_INITIAL, feed chunks in
 * order, then apply paradime_crc32_finish once. */
uint32_t paradime_crc32_update(uint32_t crc, const paradime_octet_t *data, size_t length);

uint32_t paradime_crc32_finish(uint32_t crc);

uint32_t paradime_crc32_compute(const paradime_octet_t *data, size_t length);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_UTILITY_CRC_H */
