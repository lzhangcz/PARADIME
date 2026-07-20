#include "paradime_stm32g4/gpio.h"

#include "paradime/assert.h"

#include "registers.h"

static void stm32g4_gpio_write(void *context, bool level)
{
    const paradime_stm32g4_gpio_t *me = (const paradime_stm32g4_gpio_t *)context;
    uint32_t set_mask = 1UL << me->pin_index;
    uint32_t reset_mask = set_mask << 16;
    STM32G4_GPIO_BSRR(me->port_base) = level ? set_mask : reset_mask;
}

static bool stm32g4_gpio_read(void *context)
{
    const paradime_stm32g4_gpio_t *me = (const paradime_stm32g4_gpio_t *)context;
    return (STM32G4_GPIO_IDR(me->port_base) & (1UL << me->pin_index)) != 0U;
}

static void stm32g4_gpio_toggle(void *context)
{
    const paradime_stm32g4_gpio_t *me = (const paradime_stm32g4_gpio_t *)context;
    bool is_set = (STM32G4_GPIO_ODR(me->port_base) & (1UL << me->pin_index)) != 0U;
    stm32g4_gpio_write(context, !is_set);
}

static const paradime_gpio_operations_t stm32g4_gpio_operations = {
    &stm32g4_gpio_write,
    &stm32g4_gpio_read,
    &stm32g4_gpio_toggle,
};

paradime_error_t paradime_stm32g4_gpio_init_output(paradime_stm32g4_gpio_t *me,
                                                   paradime_gpio_t *gpio, uint32_t port_base,
                                                   uint32_t pin_index)
{
    PARADIME_ASSERT(me != NULL);
    PARADIME_ASSERT(gpio != NULL);

    if (pin_index > 15U) {
        return PARADIME_ERROR_INVALID_ARGUMENT;
    }

    me->port_base = port_base;
    me->pin_index = pin_index;

    /* This milestone only drives pins on port A; enabling exactly the
     * clock that is needed keeps the port honest about what it touches. */
    if (port_base == STM32G4_GPIOA_BASE) {
        STM32G4_RCC_AHB2ENR |= STM32G4_RCC_AHB2ENR_GPIOAEN;
        /* Read the enable register back: the reference manual requires a
         * delay after enabling a peripheral clock before touching the
         * peripheral, and the read-back provides it. */
        (void)STM32G4_RCC_AHB2ENR;
    } else {
        return PARADIME_ERROR_NOT_SUPPORTED;
    }

    /* Mode 01: general-purpose output. */
    uint32_t moder = STM32G4_GPIO_MODER(port_base);
    moder &= ~(3UL << (pin_index * 2U));
    moder |= 1UL << (pin_index * 2U);
    STM32G4_GPIO_MODER(port_base) = moder;

    gpio->context = me;
    gpio->operations = &stm32g4_gpio_operations;
    return PARADIME_OK;
}
