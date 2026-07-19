#ifndef PARADIME_HARDWARE_GPIO_H
#define PARADIME_HARDWARE_GPIO_H

#include "paradime/assert.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * One digital pin. read returns the actual pin level (not the output
 * latch). Port note: on TI C2000 the implementation must use the
 * GPySET/GPyCLEAR/GPyTOGGLE registers — read-modify-write on GPyDAT can
 * silently undo a concurrent change (TRM warning); most other platforms
 * have equivalent atomic set/clear registers and should use them too.
 */
typedef struct {
    void (*write)(void *context, bool level);
    bool (*read)(void *context);
    void (*toggle)(void *context);
} paradime_gpio_operations_t;

typedef struct {
    void *context;
    const paradime_gpio_operations_t *operations;
} paradime_gpio_t;

static inline void paradime_gpio_write(const paradime_gpio_t *gpio, bool level)
{
    PARADIME_ASSERT(gpio != NULL);
    PARADIME_ASSERT(gpio->operations != NULL);

    gpio->operations->write(gpio->context, level);
}

static inline bool paradime_gpio_read(const paradime_gpio_t *gpio)
{
    PARADIME_ASSERT(gpio != NULL);
    PARADIME_ASSERT(gpio->operations != NULL);

    return gpio->operations->read(gpio->context);
}

static inline void paradime_gpio_toggle(const paradime_gpio_t *gpio)
{
    PARADIME_ASSERT(gpio != NULL);
    PARADIME_ASSERT(gpio->operations != NULL);

    gpio->operations->toggle(gpio->context);
}

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_HARDWARE_GPIO_H */
