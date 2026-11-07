/*
 * FreeRTOS configuration for the FreeRTOS template on the B-G474E-DPOW1.
 *
 * FreeRTOS is configured entirely at compile time, by the macros in this
 * one header. The kernel includes it from FreeRTOS.h, so every kernel file
 * and every application file that includes a FreeRTOS header sees the same
 * values. Anything not defined here takes the default from
 * include/FreeRTOS.h in the kernel sources (under
 * build/stm32g4/_deps/freertos_kernel-src after the first configure); read
 * that file to see every option and its default.
 *
 * Zephyr equivalent: prj.conf (Kconfig options) in zephyr_template/. Where
 * a setting has a Zephyr counterpart, the comment names it.
 *
 * Reference for every option in this file:
 * https://www.freertos.org/Documentation/02-Kernel/03-Supported-devices/02-Customization
 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include "paradime/assert.h"

/* ---- Clock and tick ---------------------------------------------------- */

/*
 * The processor clock in hertz. The kernel uses it only to program SysTick.
 * The paradime stm32g4 port leaves the chip on its reset clock, the 16 MHz
 * internal oscillator (HSI16; RM0440 section 7, "Reset and clock control (RCC)", p. 279),
 * so this must say 16 MHz. Zephyr's board definition instead runs the PLL
 * at 128 MHz and takes the value from the device tree.
 */
#define configCPU_CLOCK_HZ 16000000U

/*
 * Tick interrupts per second. 1000 gives a 1 ms tick, which is what the
 * paradime tick means (ports/freertos/src/tick.c checks this at compile
 * time). Zephyr: CONFIG_SYS_CLOCK_TICKS_PER_SEC.
 */
#define configTICK_RATE_HZ 1000U

/* A 32-bit tick count wraps after about 49 days at 1 kHz. */
#define configTICK_TYPE_WIDTH_IN_BITS TICK_TYPE_WIDTH_32_BITS

/* ---- Scheduler --------------------------------------------------------- */

/*
 * 1: a higher-priority task that becomes ready runs immediately
 * (preemptive). 0 would make tasks yield to each other explicitly.
 * Zephyr threads with a non-negative priority are preemptive the same way.
 */
#define configUSE_PREEMPTION 1

/*
 * Number of task priorities, 0 (idle, lowest) to configMAX_PRIORITIES - 1.
 * In FreeRTOS a HIGHER number is a HIGHER priority. Zephyr is the other way
 * round: a LOWER number is a higher priority. Zephyr:
 * CONFIG_NUM_PREEMPT_PRIORITIES.
 */
#define configMAX_PRIORITIES 4

/*
 * Stack size of the idle task, in words (4 bytes each on this processor),
 * not bytes. Zephyr stack sizes are in bytes.
 */
#define configMINIMAL_STACK_SIZE 128

/* ---- Memory: static allocation only (CONSTITUTION.md rule 1) ------------ */

/*
 * Allow the ...Static API (xTaskCreateStatic, xSemaphoreCreateMutexStatic),
 * where the application hands the kernel the memory for each object.
 * https://www.freertos.org/Documentation/02-Kernel/02-Kernel-features/09-Memory-management/03-Static-vs-Dynamic-memory-allocation
 */
#define configSUPPORT_STATIC_ALLOCATION 1

/*
 * Remove the dynamic API (xTaskCreate, xSemaphoreCreateMutex, ...) and with
 * it every call to pvPortMalloc. No heap_x.c file is compiled
 * (ports/freertos/CMakeLists.txt), and the build fails if an allocator
 * reaches the image. Zephyr: CONFIG_HEAP_MEM_POOL_SIZE=0.
 */
#define configSUPPORT_DYNAMIC_ALLOCATION 0

/*
 * 0: the application provides the idle task's memory through
 * vApplicationGetIdleTaskMemory (see main.c), so it is visible there. 1
 * would let the kernel declare that memory itself, still statically.
 */
#define configKERNEL_PROVIDED_STATIC_MEMORY 0

/* ---- Features ---------------------------------------------------------- */

/* Mutexes (queue.c). Zephyr: always available, K_MUTEX_DEFINE. */
#define configUSE_MUTEXES 1

/*
 * Software timers would need a timer service task and timers.c; the
 * template has no use for them. If they are ever turned on, the
 * application must also provide vApplicationGetTimerTaskMemory.
 */
#define configUSE_TIMERS 0

/* No idle or tick hook functions. */
#define configUSE_IDLE_HOOK 0
#define configUSE_TICK_HOOK 0

/*
 * 2: on every context switch, check both the stack pointer and a known
 * pattern at the end of the task's stack, and call
 * vApplicationStackOverflowHook (main.c) if either shows an overflow.
 * Zephyr: CONFIG_STACK_SENTINEL or CONFIG_MPU_STACK_GUARD.
 */
#define configCHECK_FOR_STACK_OVERFLOW 2

/* Optional API functions the template calls. */
#define INCLUDE_vTaskDelay 1

/* ---- Interrupt priorities (Cortex-M) ------------------------------------ */

/*
 * The STM32G4 interrupt controller (NVIC) implements 4 priority bits, the
 * top 4 bits of each 8-bit priority field, so priorities run 0 (most
 * urgent) to 15 (least urgent). See RM0440 section 14.1 ("NVIC main
 * features", p. 436) and PM0214 section 4.3.7 ("Interrupt priority
 * register x (NVIC_IPRx)", p. 215).
 */
#define configPRIO_BITS 4

/*
 * The kernel's own interrupts (SysTick, PendSV) run at the least urgent
 * priority, 15, shifted into the top 4 bits.
 */
#define configKERNEL_INTERRUPT_PRIORITY (15U << (8U - configPRIO_BITS))

/*
 * Interrupts at priority 5 to 15 may call ...FromISR kernel functions and
 * are masked by kernel critical sections (BASEPRI). Priorities 0 to 4 are
 * never masked by the kernel, so they must never call it. paradime's
 * critical section under FreeRTOS masks at this same threshold
 * (ports/freertos/src/critical_section.c). Must not be 0.
 * https://www.freertos.org/Documentation/02-Kernel/03-Supported-devices/04-Demos/ARM-Cortex/RTOS-Cortex-M3-M4
 */
#define configMAX_SYSCALL_INTERRUPT_PRIORITY (5U << (8U - configPRIO_BITS))

/* ---- Hand the kernel its exception vectors ------------------------------ */

/*
 * The vector table lives in ports/stm32g4/src/startup.c. Its supervisor
 * call and pendable service call entries are weak paradime_stm32g4_...
 * names, and its SysTick entry is paradime_stm32g4_systick_handler. These
 * three defines rename the kernel's handlers in port.c to those names, so
 * the kernel's strong definitions take over the vector table without
 * editing startup.c.
 *
 * The bare-metal tick (ports/stm32g4/src/tick.c) also defines
 * paradime_stm32g4_systick_handler. Calling paradime_stm32g4_tick_init in
 * a FreeRTOS firmware would pull that file in and the link fails with a
 * duplicate definition: deliberately, because it would reprogram SysTick
 * out from under the kernel. Use paradime_freertos_tick_init instead.
 */
#define vPortSVCHandler     paradime_stm32g4_supervisor_call_handler
#define xPortPendSVHandler  paradime_stm32g4_pendable_service_handler
#define xPortSysTickHandler paradime_stm32g4_systick_handler

/* ---- Debugging ---------------------------------------------------------- */

/*
 * Kernel-internal checks report through the paradime assert, which on this
 * board masks interrupts and parks the processor for a debugger
 * (ports/stm32g4/src/assert_handler.c). Zephyr: CONFIG_ASSERT.
 */
#define configASSERT(condition) PARADIME_ASSERT(condition)

#endif /* FREERTOS_CONFIG_H */
