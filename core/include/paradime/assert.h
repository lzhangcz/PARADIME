#ifndef PARADIME_ASSERT_H
#define PARADIME_ASSERT_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Compiler hint that paradime_assert_fail never returns control to its
 * caller: the default implementation aborts, and an application override must
 * never return — terminate, spin, or reset instead. Returning from an
 * override is undefined behavior because the declaration is annotated as
 * never returning. Without this, static analysis has no way to know that code
 * past a failed PARADIME_ASSERT is unreachable, and reports false-positive
 * null-dereference findings on the arguments the assert just checked.
 */
#if defined(__GNUC__) || defined(__clang__)
#define PARADIME_NORETURN __attribute__((noreturn))
#else
#define PARADIME_NORETURN
#endif

/*
 * Called when a PARADIME_ASSERT condition fails. The library ships a default
 * implementation that calls abort(). An application overrides it by defining
 * its own paradime_assert_fail: the linker prefers application objects over
 * static-library members, so the default is simply never pulled in.
 */
void paradime_assert_fail(const char *file, int line) PARADIME_NORETURN;

/* Set to 0 to compile all asserts out. */
#ifndef PARADIME_ASSERT_ENABLED
#define PARADIME_ASSERT_ENABLED 1
#endif

/* Set to 0 to keep asserts but drop file-path strings (flash cost). */
#ifndef PARADIME_ASSERT_FILENAMES
#define PARADIME_ASSERT_FILENAMES 1
#endif

/*
 * Assert an API contract (e.g. non-null pointers). Contract violations are
 * caller bugs and assert; normal runtime conditions return paradime_error_t.
 */
#if PARADIME_ASSERT_ENABLED
#if PARADIME_ASSERT_FILENAMES
#define PARADIME_ASSERT(condition)                                                                 \
    ((condition) ? (void)0 : paradime_assert_fail(__FILE__, __LINE__))
#else
#define PARADIME_ASSERT(condition) ((condition) ? (void)0 : paradime_assert_fail("", __LINE__))
#endif
#else
#define PARADIME_ASSERT(condition) ((void)0)
#endif

#ifdef __cplusplus
}
#endif

#endif /* PARADIME_ASSERT_H */
