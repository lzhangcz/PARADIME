#ifndef PARADIME_TYPES_H
#define PARADIME_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * One logical octet (8 bits of data) per array element.
 *
 * On most machines this is an 8-bit byte. On TI C2000 the smallest
 * addressable unit is 16 bits, so an octet occupies a 16-bit word there.
 * Values must always stay <= 0xFF. Core code never uses the fixed-width
 * 8-bit type.
 */
typedef uint_least8_t paradime_octet_t;

/* Number of elements in a statically sized array. */
#define PARADIME_ARRAY_LENGTH(array) (sizeof(array) / sizeof((array)[0]))

/*
 * Recover a pointer to the enclosing structure from a pointer to one of its
 * members. Used with intrusive containers: the container stores
 * paradime_list_node_t members, and this macro maps a node back to the
 * structure that embeds it.
 */
#define PARADIME_CONTAINER_OF(pointer, type, member)                                               \
    ((type *)(void *)((char *)(void *)(pointer) - offsetof(type, member)))

/*
 * Compile-time assertion. The name becomes the diagnostic message, so a
 * failure reads "static assertion failed: <name>". C (since C11) spells it
 * _Static_assert; the host tests include this header from C++, where the
 * keyword is static_assert.
 */
#ifdef __cplusplus
#define PARADIME_STATIC_ASSERT(condition, name) static_assert(condition, #name)
#else
#define PARADIME_STATIC_ASSERT(condition, name) _Static_assert(condition, #name)
#endif

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_TYPES_H */
