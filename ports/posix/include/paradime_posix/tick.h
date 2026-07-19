#ifndef PARADIME_POSIX_TICK_H
#define PARADIME_POSIX_TICK_H

#include "paradime/error.h"
#include "paradime/hardware/tick.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Millisecond tick source backed by the monotonic clock. The 32-bit count
 * wraps roughly every 49.7 days, which the core's timers handle exactly. */
paradime_error_t paradime_posix_tick_init(paradime_tick_t *tick);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_POSIX_TICK_H */
