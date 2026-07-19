#ifndef PARADIME_UTILITY_RUNNABLE_H
#define PARADIME_UTILITY_RUNNABLE_H

#include "paradime/assert.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * The single-method interface for anything the framework can execute:
 * a context pointer and a function that receives it. Modules that want to
 * be schedulable expose a paradime_runnable_t.
 */
typedef struct {
    void *context;
    void (*run)(void *context);
} paradime_runnable_t;

static inline void paradime_runnable_run(const paradime_runnable_t *runnable)
{
    PARADIME_ASSERT(runnable != NULL);
    PARADIME_ASSERT(runnable->run != NULL);

    runnable->run(runnable->context);
}

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_UTILITY_RUNNABLE_H */
