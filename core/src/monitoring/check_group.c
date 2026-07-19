#include "paradime/monitoring/check_group.h"

#include "paradime/assert.h"

static void check_group_run(void *context)
{
    paradime_check_group_t *me = (paradime_check_group_t *)context;
    for (size_t index = 0U; index < me->count; ++index) {
        paradime_check_run(&me->members[index]);
    }
}

static bool check_group_is_tripped(const void *context)
{
    const paradime_check_group_t *me = (const paradime_check_group_t *)context;
    for (size_t index = 0U; index < me->count; ++index) {
        if (paradime_check_is_tripped(&me->members[index])) {
            return true;
        }
    }
    return false;
}

static void check_group_reset(void *context)
{
    paradime_check_group_t *me = (paradime_check_group_t *)context;
    for (size_t index = 0U; index < me->count; ++index) {
        paradime_check_reset(&me->members[index]);
    }
}

static const paradime_check_operations_t check_group_operations = {
    &check_group_run,
    &check_group_is_tripped,
    &check_group_reset,
};

paradime_error_t paradime_check_group_init(paradime_check_group_t *me,
                                           const paradime_check_t *members, size_t count)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(members != NULL);

    if (count == 0U) {
        return PARADIME_ERROR_INVALID_ARGUMENT;
    }

    me->members = members;
    me->count = count;
    return PARADIME_OK;
}

paradime_check_t paradime_check_group_as_check(paradime_check_group_t *me)
{
    PARADIME_ASSERT(me != NULL);

    paradime_check_t check = {me, &check_group_operations};
    return check;
}
