#ifndef PARADIME_ZEPHYR_MUTEX_H
#define PARADIME_ZEPHYR_MUTEX_H

#include <zephyr/kernel.h>

#include "paradime/error.h"
#include "paradime/os/mutex.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * A paradime mutex backed by a Zephyr kernel mutex (struct k_mutex). The
 * caller owns this object, usually as a static variable, so nothing is
 * allocated (CONSTITUTION.md rule 1).
 *
 * Zephyr mutexes use priority inheritance, like FreeRTOS mutexes. Unlike
 * the mutex the FreeRTOS port uses, a k_mutex is recursive: the holder may
 * lock it again (and must unlock it as many times). paradime's contract
 * (paradime/os/mutex.h) forbids relying on that, so code behaves the same
 * on both ports.
 * https://docs.zephyrproject.org/latest/kernel/services/synchronization/mutexes.html
 */
typedef struct {
    struct k_mutex kernel_mutex; /* private */
} paradime_zephyr_mutex_t;

/*
 * Initialize the kernel mutex inside *me and bind *mutex to it. Locking
 * waits forever. Unlocking a mutex the calling thread does not hold
 * (whether it is free or held by another thread) reports
 * PARADIME_ERROR_STATE.
 */
paradime_error_t paradime_zephyr_mutex_init(paradime_zephyr_mutex_t *me, paradime_mutex_t *mutex);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_ZEPHYR_MUTEX_H */
