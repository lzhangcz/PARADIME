/*
 * paradime assert handler for Zephyr: print where the assert failed, then
 * k_panic(), which raises a fatal error. Zephyr's fatal error handler
 * prints the faulting thread and registers, then halts (or resets, when
 * CONFIG_RESET_ON_FATAL_ERROR is set).
 * https://docs.zephyrproject.org/latest/kernel/services/other/fatal.html
 */
#include "paradime/assert.h"

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

void paradime_assert_fail(const char *file, int line)
{
    printk("paradime assert failed: %s:%d\n", file, line);
    k_panic();
    /* k_panic() does not return, but is not declared that way on every
     * architecture; this loop keeps the _Noreturn promise either way. */
    for (;;) {
    }
}
