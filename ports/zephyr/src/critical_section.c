/*
 * Critical section for Zephyr: irq_lock() masks interrupts and returns a
 * key holding the previous state, and irq_unlock(key) restores it, so
 * critical sections nest. That matches paradime's enter-returns-state
 * interface exactly.
 *
 * On Cortex-M, Zephyr's irq_lock() raises BASEPRI rather than setting
 * PRIMASK, so "zero latency" interrupts (CONFIG_ZERO_LATENCY_IRQS) keep
 * running: the same idea as configMAX_SYSCALL_INTERRUPT_PRIORITY in
 * FreeRTOS.
 * https://docs.zephyrproject.org/latest/kernel/services/interrupts.html
 */
#include "paradime/os/critical_section.h"

#include <zephyr/irq.h>

paradime_critical_section_state_t paradime_critical_section_enter(void)
{
    return (paradime_critical_section_state_t)irq_lock();
}

void paradime_critical_section_exit(paradime_critical_section_state_t state)
{
    irq_unlock((unsigned int)state);
}
