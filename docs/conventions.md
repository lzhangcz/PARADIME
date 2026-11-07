# PARADIME Conventions

Every module in this repository follows these rules. They are enforced
mechanically where possible (clang-format, clang-tidy, CI grep checks) and by
review otherwise.

## Naming

- Every public identifier starts with `paradime_` (functions, types) or
  `PARADIME_` (macros, enum values). C has no namespaces; the prefix is the
  namespace.
- snake_case for functions, types, variables. Types end in `_t`.
- **Full spelled-out words. No invented acronyms or abbreviations.**
  `ring_buffer` not `ringbuf`, `scheduler` not `sched`, `error` not `err`,
  `state_machine` not `fsm`, `context` not `ctx`, `length` not `len`.
  Industry-standard hardware terms are used as-is because the acronym *is*
  the clearest name: UART, GPIO, PWM, ADC, CRC, USB, COBS.
- Header files carry no prefix; the include path provides it:
  `#include "paradime/utility/ring_buffer.h"`.
- Include guards: `PARADIME_<PATH>_<FILE>_H`, e.g.
  `PARADIME_UTILITY_RING_BUFFER_H`.

## Object idiom

- Objects are plain public structs, allocated by the caller (usually
  `static`). Struct fields are private by convention: a `/* private */`
  comment marks them, and application code never touches them.
- Constructors are `paradime_error_t paradime_x_init(paradime_x_t *me, ...)`.
  The receiver parameter is always named `me` and always comes first.
- No heap, ever, in any embedded code: core, ports, examples and firmware
  (see [CONSTITUTION.md](../CONSTITUTION.md) rule 1). Variable-size storage
  (buffers, queues) is a caller-provided backing array passed to `_init`.
  Every firmware build fails if an allocator ends up in the image.
- House style for configuration: C11 designated initializers, usually as a
  compound literal:

      paradime_ring_buffer_t buffer;
      static paradime_octet_t storage[64];
      paradime_ring_buffer_init(&buffer, storage, PARADIME_ARRAY_LENGTH(storage));

## Interfaces (polymorphism)

- Single-method interfaces are a fat pointer:
  `typedef struct { void *context; void (*run)(void *context); } paradime_runnable_t;`
- Multi-method interfaces (hardware, operating system) are a
  context + const operations-table pair; the table lives in flash:

      typedef struct {
          paradime_error_t (*write)(void *context, const paradime_octet_t *data, size_t length);
      } paradime_uart_operations_t;
      typedef struct { void *context; const paradime_uart_operations_t *operations; } paradime_uart_t;

  Callers go through static-inline dispatch wrappers, never through the
  table directly.

## Error handling

- One enum for the whole library: `paradime_error_t` in `paradime/error.h`.
  `PARADIME_OK` is `0`. Functions that can fail return it; output values go
  through pointer parameters.
- Pure queries that cannot fail return their value directly
  (`bool paradime_ring_buffer_is_empty(...)`).
- **Contract violations assert; runtime conditions return errors.** Passing a
  null pointer is a bug in the caller → `PARADIME_ASSERT`. A full buffer is a
  normal runtime condition → `PARADIME_ERROR_FULL`.

## Assert

- `PARADIME_ASSERT(condition)` from `paradime/assert.h`. Never `<assert.h>`
  in core.
- On failure it calls `paradime_assert_fail(file, line)`. The library ships a
  default implementation (calls `abort()`); an application overrides it by
  defining its own `paradime_assert_fail` — the linker then prefers the
  application's symbol over the static library's.
- `PARADIME_ASSERT_ENABLED=0` compiles all asserts out;
  `PARADIME_ASSERT_FILENAMES=0` keeps asserts but drops file-path strings
  (flash cost).
- The declaration carries `PARADIME_NORETURN`: any override must never return — terminate, spin, or reset instead. An override that returns is undefined behavior, because the compiler is allowed to remove everything after a failed assertion.

## Portability (the C2000 rules)

TI C2000 has `CHAR_BIT == 16`: `uint8_t` does not exist there and
byte-pointer tricks silently break.

- **Never use `uint8_t` in `core/`** (CI enforces this with a grep check).
- Octet data (buffers, wire formats) uses `paradime_octet_t`
  (`uint_least8_t`): one logical octet per array element, value ≤ 0xFF,
  whatever the storage width.
- Serialization is explicit shift/mask — never `memcpy` through `char *`
  to reinterpret representations.
- Never assume `sizeof(int) == 4` or struct layout. Guard boundary
  assumptions with `PARADIME_STATIC_ASSERT`.
- All tick/time arithmetic is unsigned and rollover-safe.

## Testing

- Every core module has a GoogleTest file `tests/host/test_<module>.cpp`,
  written test-first, landing in the same commit series as the module.
- Tests include C headers inside `extern "C" { }`.
- Hardware and operating-system dependencies are faked with test-owned
  operations tables (hand-rolled fakes in `tests/host/support/`), not
  mocking frameworks.

## Formatting

- `clang-format` (config at repository root) is the single source of truth
  for layout; CI rejects unformatted code. Use clang-format 18 or newer.
