#include "paradime/os/critical_section.h"

/*
 * Default no-op critical section for hosted builds (nothing to mask on a
 * desktop test process). Ports override both functions.
 */
paradime_critical_section_state_t paradime_critical_section_enter(void)
{
    return 0U;
}

void paradime_critical_section_exit(paradime_critical_section_state_t state)
{
    (void)state;
}
