#ifndef PARADIME_HARDWARE_PWM_H
#define PARADIME_HARDWARE_PWM_H

#include "paradime/assert.h"
#include "paradime/error.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Pulse-width-modulated output with a normalized duty cycle. A
 * duty_normalized of 0 maps to always inactive, and 0xFFFF maps to always
 * active; the port converts that normalized value into timer counts
 * against its own configured period (ePWM TBPRD/CMPA on C2000, TIM
 * ARR/CCR on STM32). Carrier frequency, dead time, and high-resolution
 * extensions are deliberately outside this interface: they are
 * port-initialization concerns, fixed when the port configures the timer,
 * not something this dispatch surface exposes.
 */
typedef struct {
    paradime_error_t (*start)(void *context);
    paradime_error_t (*stop)(void *context);
    paradime_error_t (*set_duty)(void *context, uint16_t duty_normalized);
} paradime_pwm_operations_t;

typedef struct {
    void *context;
    const paradime_pwm_operations_t *operations;
} paradime_pwm_t;

static inline paradime_error_t paradime_pwm_start(const paradime_pwm_t *pwm)
{
    PARADIME_ASSERT(pwm != NULL);
    PARADIME_ASSERT(pwm->operations != NULL);

    return pwm->operations->start(pwm->context);
}

static inline paradime_error_t paradime_pwm_stop(const paradime_pwm_t *pwm)
{
    PARADIME_ASSERT(pwm != NULL);
    PARADIME_ASSERT(pwm->operations != NULL);

    return pwm->operations->stop(pwm->context);
}

static inline paradime_error_t paradime_pwm_set_duty(const paradime_pwm_t *pwm,
                                                     uint16_t duty_normalized)
{
    PARADIME_ASSERT(pwm != NULL);
    PARADIME_ASSERT(pwm->operations != NULL);

    return pwm->operations->set_duty(pwm->context, duty_normalized);
}

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_HARDWARE_PWM_H */
