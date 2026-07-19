#ifndef PARADIME_HARDWARE_TICK_H
#define PARADIME_HARDWARE_TICK_H

#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Tick source: a free-running, monotonically increasing 32-bit counter that
 * wraps around at 0xFFFFFFFF. The tick frequency is defined by whoever
 * provides the implementation (a hardware timer on a port, a fake in
 * tests). Consumers must only ever use differences of counts (now - start),
 * which stay exact across the wrap.
 *
 * This is a hardware interface: a context pointer plus a table of function
 * pointers that lives in read-only memory. Ports implement it; core code
 * only calls through the dispatch wrapper below.
 */
typedef struct {
    uint32_t (*get_count)(void *context);
} paradime_tick_operations_t;

typedef struct {
    void *context;
    const paradime_tick_operations_t *operations;
} paradime_tick_t;

static inline uint32_t paradime_tick_get_count(const paradime_tick_t *tick)
{
    return tick->operations->get_count(tick->context);
}

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_HARDWARE_TICK_H */
