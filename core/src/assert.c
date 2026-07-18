#include "paradime/assert.h"

#include <stdlib.h>

/*
 * Default assert handler: terminate. Applications and ports override this by
 * defining their own paradime_assert_fail (e.g. disable interrupts, record
 * the location, reset).
 */
void paradime_assert_fail(const char *file, int line)
{
    (void)file;
    (void)line;
    abort();
}
