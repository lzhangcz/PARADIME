#include "paradime/utility/list.h"

#include "paradime/assert.h"

static void insert_between(paradime_list_node_t *node, paradime_list_node_t *before,
                           paradime_list_node_t *after)
{
    node->previous = before;
    node->next = after;
    before->next = node;
    after->previous = node;
}

paradime_error_t paradime_list_init(paradime_list_t *me)
{
    PARADIME_ASSERT(me != NULL);

    me->sentinel.next = &me->sentinel;
    me->sentinel.previous = &me->sentinel;
    me->count = 0U;
    return PARADIME_OK;
}

paradime_error_t paradime_list_append(paradime_list_t *me, paradime_list_node_t *node)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(node != NULL);
    PARADIME_ASSERT(node->next == NULL);
    PARADIME_ASSERT(node->previous == NULL);

    insert_between(node, me->sentinel.previous, &me->sentinel);
    me->count += 1U;
    return PARADIME_OK;
}

paradime_error_t paradime_list_prepend(paradime_list_t *me, paradime_list_node_t *node)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(node != NULL);
    PARADIME_ASSERT(node->next == NULL);
    PARADIME_ASSERT(node->previous == NULL);

    insert_between(node, &me->sentinel, me->sentinel.next);
    me->count += 1U;
    return PARADIME_OK;
}

paradime_error_t paradime_list_remove(paradime_list_t *me, paradime_list_node_t *node)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(node != NULL);
    PARADIME_ASSERT(node->next != NULL);
    PARADIME_ASSERT(node->previous != NULL);
    PARADIME_ASSERT(me->count > 0U);

    node->previous->next = node->next;
    node->next->previous = node->previous;
    node->next = NULL;
    node->previous = NULL;
    me->count -= 1U;
    return PARADIME_OK;
}

bool paradime_list_is_empty(const paradime_list_t *me)
{
    PARADIME_ASSERT(me != NULL);

    return me->count == 0U;
}

size_t paradime_list_count(const paradime_list_t *me)
{
    PARADIME_ASSERT(me != NULL);

    return me->count;
}

paradime_list_node_t *paradime_list_first(paradime_list_t *me)
{
    PARADIME_ASSERT(me != NULL);

    return (me->sentinel.next == &me->sentinel) ? NULL : me->sentinel.next;
}

paradime_list_node_t *paradime_list_next(paradime_list_t *me, paradime_list_node_t *node)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(node != NULL);

    return (node->next == &me->sentinel) ? NULL : node->next;
}
