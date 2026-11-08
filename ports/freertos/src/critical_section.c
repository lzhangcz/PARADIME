/*
 * Critical section for firmware running FreeRTOS.
 *
 * The bare-metal version (ports/stm32g4/src/critical_section.S) sets
 * PRIMASK, which masks every interrupt. Under FreeRTOS this uses the
 * kernel's own mask instead: the BASEPRI register is raised to
 * configMAX_SYSCALL_INTERRUPT_PRIORITY, which blocks every interrupt that
 * may call FreeRTOS functions (and the kernel's own tick and context
 * switch), while interrupts more urgent than that threshold keep running.
 * That is the point of the threshold: time-critical interrupts that never
 * touch the kernel are never delayed by it.
 *
 * The ..._FROM_ISR pair is used because it returns the previous mask, so
 * critical sections nest and can be entered from both tasks and
 * interrupts, exactly matching paradime's enter-returns-state interface.
 * See "Interrupt priorities" in
 * https://www.freertos.org/Documentation/02-Kernel/03-Supported-devices/04-Demos/ARM-Cortex/RTOS-Cortex-M3-M4
 *
 * Like the PRIMASK version, this file is compiled straight into the
 * firmware executable (not into an archive) so it replaces core's default
 * definitions; see ports/stm32g4/CMakeLists.txt.
 */
#include "paradime/os/critical_section.h"

#include "FreeRTOS.h"

paradime_critical_section_state_t paradime_critical_section_enter(void)
{
    return (paradime_critical_section_state_t)portSET_INTERRUPT_MASK_FROM_ISR();
}

void paradime_critical_section_exit(paradime_critical_section_state_t state)
{
    portCLEAR_INTERRUPT_MASK_FROM_ISR(state);
}
