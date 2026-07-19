#ifndef PARADIME_MONITORING_CHECK_GROUP_H
#define PARADIME_MONITORING_CHECK_GROUP_H

#include "paradime/error.h"
#include "paradime/monitoring/check.h"
#include "paradime/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Composite check over a caller-provided array of member checks: run runs
 * every member, is_tripped is true when any member is tripped, reset resets
 * every member. The members array must outlive the group.
 */
typedef struct {
    const paradime_check_t *members; /* private */
    size_t count;                    /* private */
} paradime_check_group_t;

paradime_error_t paradime_check_group_init(paradime_check_group_t *me,
                                           const paradime_check_t *members, size_t count);

paradime_check_t paradime_check_group_as_check(paradime_check_group_t *me);

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_MONITORING_CHECK_GROUP_H */
