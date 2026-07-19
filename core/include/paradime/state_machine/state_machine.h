#ifndef PARADIME_STATE_MACHINE_STATE_MACHINE_H
#define PARADIME_STATE_MACHINE_STATE_MACHINE_H

#include "paradime/error.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Flat state machine. States are immutable descriptors (usually const, in
 * read-only memory) holding optional entry/run/exit hooks and an optional
 * name for logging. The machine holds one shared context pointer that every
 * hook receives. Transitions run the current state's exit hook, then the
 * next state's entry hook; a transition to the current state re-runs both.
 * Calling transition from inside a run hook is safe and common. Do not
 * call transition from inside an exit hook: the outer transition would
 * overwrite the inner one's target without exiting it.
 */
typedef struct {
    void (*entry)(void *context); /* may be NULL */
    void (*run)(void *context);   /* may be NULL */
    void (*exit)(void *context);  /* may be NULL */
    const char *name;             /* may be NULL; for logging only */
} paradime_state_t;

typedef struct {
    const paradime_state_t *current_state; /* private; NULL until started */
    void *context;                         /* private */
} paradime_state_machine_t;

paradime_error_t paradime_state_machine_init(paradime_state_machine_t *me, void *context);

/* Enter the initial state (runs its entry hook). Asserts if already
 * started. */
void paradime_state_machine_start(paradime_state_machine_t *me,
                                  const paradime_state_t *initial_state);

/* Run the current state's run hook. Asserts if not started. */
void paradime_state_machine_run(paradime_state_machine_t *me);

/* Leave the current state (exit hook) and enter the next (entry hook). */
void paradime_state_machine_transition(paradime_state_machine_t *me,
                                       const paradime_state_t *next_state);

const paradime_state_t *paradime_state_machine_current_state(const paradime_state_machine_t *me);

/* True when the machine is exactly in the given state (pointer identity). */
bool paradime_state_machine_is_in(const paradime_state_machine_t *me,
                                  const paradime_state_t *state);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_STATE_MACHINE_STATE_MACHINE_H */
