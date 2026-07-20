#include "paradime/assert.h"
#include "paradime/os/critical_section.h"

/*
 * Assert override for the board: mask interrupts and park the processor so
 * a debugger finds the failure exactly where it happened. Never returns,
 * as the declaration requires.
 */
void paradime_assert_fail(const char *file, int line)
{
    (void)file;
    (void)line;
    (void)paradime_critical_section_enter();
    for (;;) {
    }
}
