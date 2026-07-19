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
 * Compile-time assertion usable in C99 (shim for C11 _Static_assert).
 * Fails compilation with a negative array size when the condition is false.
 */
#define PARADIME_STATIC_ASSERT(condition, name)                                                    \
    typedef char paradime_static_assert_##name[(condition) ? 1 : -1]

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_TYPES_H */
