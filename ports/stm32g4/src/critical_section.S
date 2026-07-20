/* Interrupt-state save/disable/restore via the PRIMASK register.
 * Overrides the library's no-op default at link time. */
    .syntax unified
    .cpu cortex-m4
    .thumb

    .global paradime_critical_section_enter
    .type paradime_critical_section_enter, %function
paradime_critical_section_enter:
    mrs r0, primask
    cpsid i
    bx lr

    .global paradime_critical_section_exit
    .type paradime_critical_section_exit, %function
paradime_critical_section_exit:
    msr primask, r0
    bx lr
