#ifndef PARADIME_OS_CRITICAL_SECTION_H
#define PARADIME_OS_CRITICAL_SECTION_H

#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Interrupt-safe critical section, provided at link time by the port.
 * enter returns the interrupt state to restore; exit restores it, so
 * critical sections nest correctly (each exit receives the value returned
 * by its matching enter).
 *
 * The library ships a default no-op implementation for hosted builds. A
 * port overrides it by defining both symbols (for example: save PRIMASK and
 * disable interrupts on Cortex-M; save INTM and set it on C2000) — the
 * linker prefers the port's object over the static-library member.
 */
typedef uint32_t paradime_critical_section_state_t;

paradime_critical_section_state_t paradime_critical_section_enter(void);

void paradime_critical_section_exit(paradime_critical_section_state_t state);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_OS_CRITICAL_SECTION_H */
