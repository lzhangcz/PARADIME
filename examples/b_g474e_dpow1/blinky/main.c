/*
 * Blinky, the PARADIME way: the on-board blue LED (LD2, pin PA15) toggles
 * every 500 milliseconds — driven by the cooperative scheduler over the
 * SysTick tick source, through the frozen gpio interface. PA15 boots as
 * JTDI with a pull-up (the LED glows dimly at reset); the board debugs over
 * SWD, so JTDI is unused and PA15 is free to drive as a plain output.
 */
#include "paradime/utility/scheduler.h"
#include "paradime_stm32g4/gpio.h"
#include "paradime_stm32g4/tick.h"

#define STM32G4_GPIOA_BASE_ADDRESS 0x48000000U
#define LED_PIN_INDEX              15U
#define BLINK_PERIOD_TICKS         500U

static paradime_gpio_t led;

static void toggle_led(void *context)
{
    (void)context;
    paradime_gpio_toggle(&led);
}

int main(void)
{
    paradime_tick_t tick;
    if (paradime_stm32g4_tick_init(&tick) != PARADIME_OK) {
        return 1;
    }

    static paradime_stm32g4_gpio_t led_pin;
    if (paradime_stm32g4_gpio_init_output(&led_pin, &led, STM32G4_GPIOA_BASE_ADDRESS,
                                          LED_PIN_INDEX) != PARADIME_OK) {
        return 1;
    }

    static paradime_scheduler_slot_t slots[1];
    paradime_scheduler_t scheduler;
    if (paradime_scheduler_init(&scheduler, &tick, slots, 1U) != PARADIME_OK) {
        return 1;
    }
    paradime_runnable_t blink = {NULL, &toggle_led};
    if (paradime_scheduler_add(&scheduler, blink, BLINK_PERIOD_TICKS) != PARADIME_OK) {
        return 1;
    }

    for (;;) {
        paradime_scheduler_run_pending(&scheduler);
    }
}
