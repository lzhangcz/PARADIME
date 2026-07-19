#include "paradime/state_machine/state_machine.h"

#include "paradime/assert.h"

paradime_error_t paradime_state_machine_init(paradime_state_machine_t *me, void *context)
{
    PARADIME_ASSERT(me != NULL);

    me->current_state = NULL;
    me->context = context;
    return PARADIME_OK;
}

void paradime_state_machine_start(paradime_state_machine_t *me,
                                  const paradime_state_t *initial_state)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(initial_state != NULL);
    PARADIME_ASSERT(me->current_state == NULL);

    me->current_state = initial_state;
    if (initial_state->entry != NULL) {
        initial_state->entry(me->context);
    }
}

void paradime_state_machine_run(paradime_state_machine_t *me)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(me->current_state != NULL);

    if (me->current_state->run != NULL) {
        me->current_state->run(me->context);
    }
}

void paradime_state_machine_transition(paradime_state_machine_t *me,
                                       const paradime_state_t *next_state)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(next_state != NULL);
    PARADIME_ASSERT(me->current_state != NULL);

    if (me->current_state->exit != NULL) {
        me->current_state->exit(me->context);
    }
    me->current_state = next_state;
    if (next_state->entry != NULL) {
        next_state->entry(me->context);
    }
}

const paradime_state_t *paradime_state_machine_current_state(const paradime_state_machine_t *me)
{
    PARADIME_ASSERT(me != NULL);

    return me->current_state;
}

bool paradime_state_machine_is_in(const paradime_state_machine_t *me, const paradime_state_t *state)
{
    PARADIME_ASSERT(me != NULL);

    return me->current_state == state;
}
