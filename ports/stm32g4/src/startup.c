/*
 * Startup for the STM32G474: the vector table and the reset handler that
 * prepares the C runtime (copy initialized data from flash, zero the
 * uninitialized data, call main). Compiled into every firmware image so
 * the vector table is always present in the link.
 *
 * This file uses GNU extensions (section attributes) by design; the port
 * builds with extensions enabled.
 */
#include <stdint.h>

#include "registers.h"

extern uint32_t _estack;
extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;

extern int main(void);

void paradime_stm32g4_reset_handler(void);
void paradime_stm32g4_systick_handler(void);

static void default_handler(void)
{
    for (;;) {
    }
}

__attribute__((section(".vector_table"), used)) static void (*const vector_table[])(void) = {
    (void (*)(void))(uintptr_t)&_estack, /* initial stack pointer */
    &paradime_stm32g4_reset_handler,     /* reset */
    &default_handler,                    /* non-maskable interrupt */
    &default_handler,                    /* hard fault */
    &default_handler,                    /* memory management fault */
    &default_handler,                    /* bus fault */
    &default_handler,                    /* usage fault */
    0,
    0,
    0,
    0,                                 /* reserved */
    &default_handler,                  /* supervisor call */
    &default_handler,                  /* debug monitor */
    0,                                 /* reserved */
    &default_handler,                  /* pendable service call */
    &paradime_stm32g4_systick_handler, /* system tick */
    /* External interrupt vectors are appended here as peripherals need them. */
};

void paradime_stm32g4_reset_handler(void)
{
    /* Grant full access to the floating-point coprocessor before any code
     * that might use it runs: the build uses the hard-float convention, and
     * a floating-point instruction with the coprocessor disabled locks the
     * processor in a fault loop. */
    STM32G4_CPACR |= STM32G4_CPACR_FULL_ACCESS_CP10_CP11;
    __asm__ volatile("dsb");
    __asm__ volatile("isb");

    const uint32_t *source = &_sidata;
    for (uint32_t *destination = &_sdata; destination < &_edata; ++destination) {
        *destination = *source;
        ++source;
    }
    for (uint32_t *destination = &_sbss; destination < &_ebss; ++destination) {
        *destination = 0U;
    }

    (void)main();

    for (;;) {
    }
}
