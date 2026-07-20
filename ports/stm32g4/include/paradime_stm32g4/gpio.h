#ifndef PARADIME_STM32G4_GPIO_H
#define PARADIME_STM32G4_GPIO_H

#include "paradime/error.h"
#include "paradime/hardware/gpio.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * One pin behind the frozen gpio interface. Writes go through the atomic
 * set/reset register; toggle reads the output latch and writes the
 * opposite half of it, so drive a given pin from one execution context
 * only. The context struct is caller-allocated and must outlive the pin.
 */
typedef struct {
    uint32_t port_base; /* private */
    uint32_t pin_index; /* private */
} paradime_stm32g4_gpio_t;

/* Configure the pin as a push-pull output (enables the port clock) and
 * fill the frozen interface view in *gpio. */
paradime_error_t paradime_stm32g4_gpio_init_output(paradime_stm32g4_gpio_t *me,
                                                   paradime_gpio_t *gpio, uint32_t port_base,
                                                   uint32_t pin_index);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_STM32G4_GPIO_H */
