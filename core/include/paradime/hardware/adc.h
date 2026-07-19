#ifndef PARADIME_HARDWARE_ADC_H
#define PARADIME_HARDWARE_ADC_H

#include "paradime/assert.h"
#include "paradime/error.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Analog-to-digital converter channel. read returns the most recently
 * completed conversion as right-aligned raw counts; how conversions are
 * triggered and sequenced is configured by the port, not exposed here.
 * full_scale_counts returns the maximum possible count for the channel's
 * resolution (4095 for a 12-bit converter, 65535 for a 16-bit converter),
 * so callers can scale a reading into physical units without needing to
 * know the resolution themselves.
 */
typedef struct {
    paradime_error_t (*read)(void *context, uint16_t *counts);
    uint16_t (*full_scale_counts)(void *context);
} paradime_adc_operations_t;

typedef struct {
    void *context;
    const paradime_adc_operations_t *operations;
} paradime_adc_t;

static inline paradime_error_t paradime_adc_read(const paradime_adc_t *adc, uint16_t *counts)
{
    PARADIME_ASSERT(adc != NULL);
    PARADIME_ASSERT(adc->operations != NULL);

    return adc->operations->read(adc->context, counts);
}

static inline uint16_t paradime_adc_full_scale_counts(const paradime_adc_t *adc)
{
    PARADIME_ASSERT(adc != NULL);
    PARADIME_ASSERT(adc->operations != NULL);

    return adc->operations->full_scale_counts(adc->context);
}

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_HARDWARE_ADC_H */
