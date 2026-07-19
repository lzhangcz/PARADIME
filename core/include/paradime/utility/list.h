#ifndef PARADIME_UTILITY_LIST_H
#define PARADIME_UTILITY_LIST_H

#include "paradime/error.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Intrusive doubly-linked list. The caller embeds paradime_list_node_t in
 * its own structure and recovers the structure from a node with
 * PARADIME_CONTAINER_OF. The list allocates nothing.
 *
 * Nodes must be zero-initialized before first use (static storage already
 * is). A node that is not in a list has both pointers NULL; remove restores
 * that state, so double-append and double-remove are caught by asserts.
 *
 * Concurrency: not interrupt-safe. Guard lists shared with interrupt
 * handlers using the critical section (paradime/os/critical_section.h).
 *
 * Always pass a node to the same list it was inserted into; the functions
 * cannot detect a node paired with the wrong list.
 */
typedef struct paradime_list_node {
    struct paradime_list_node *next;     /* private */
    struct paradime_list_node *previous; /* private */
} paradime_list_node_t;

typedef struct {
    paradime_list_node_t sentinel; /* private */
    size_t count;                  /* private */
} paradime_list_t;

paradime_error_t paradime_list_init(paradime_list_t *me);

/* Insert at the tail. The node must not currently be in any list. */
paradime_error_t paradime_list_append(paradime_list_t *me, paradime_list_node_t *node);

/* Insert at the head. The node must not currently be in any list. */
paradime_error_t paradime_list_prepend(paradime_list_t *me, paradime_list_node_t *node);

/* Unlink a node that is currently in this list and re-zero its pointers. */
paradime_error_t paradime_list_remove(paradime_list_t *me, paradime_list_node_t *node);

bool paradime_list_is_empty(const paradime_list_t *me);

size_t paradime_list_count(const paradime_list_t *me);

/* First node, or NULL when the list is empty. */
paradime_list_node_t *paradime_list_first(paradime_list_t *me);

/* Node after the given one, or NULL when the given node is the last. */
paradime_list_node_t *paradime_list_next(paradime_list_t *me, paradime_list_node_t *node);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_UTILITY_LIST_H */
