#ifndef PARADIME_FREERTOS_MUTEX_H
#define PARADIME_FREERTOS_MUTEX_H

#include "FreeRTOS.h"
#include "semphr.h"

#include "paradime/error.h"
#include "paradime/os/mutex.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * A paradime mutex backed by a FreeRTOS mutex semaphore. The caller owns
 * this object (usually as a static variable); the semaphore's control block
 * lives inside it, so nothing is allocated (CONSTITUTION.md rule 1).
 *
 * FreeRTOS mutexes support priority inheritance: while a low-priority task
 * holds the mutex, a higher-priority task waiting for it temporarily lends
 * its priority to the holder, so a medium-priority task cannot starve both.
 * https://www.freertos.org/Documentation/02-Kernel/02-Kernel-features/02-Queues-mutexes-and-semaphores/04-Mutexes
 */
typedef struct {
    StaticSemaphore_t storage; /* private */
    SemaphoreHandle_t handle;  /* private */
} paradime_freertos_mutex_t;

/*
 * Create the semaphore inside *me and bind *mutex to it. Locking waits
 * forever.
 *
 * The underlying FreeRTOS mutex is not recursive (that would be
 * xSemaphoreCreateRecursiveMutexStatic): a task that locks it twice waits
 * on itself forever. Unlocking a mutex that nobody holds reports
 * PARADIME_ERROR_STATE. Unlocking one that another task holds trips the
 * kernel's own configASSERT (in xTaskPriorityDisinherit); with asserts
 * turned off it would wrongly release the other task's lock. Both cases
 * break paradime's mutex contract (paradime/os/mutex.h).
 */
paradime_error_t paradime_freertos_mutex_init(paradime_freertos_mutex_t *me,
                                              paradime_mutex_t *mutex);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_FREERTOS_MUTEX_H */
