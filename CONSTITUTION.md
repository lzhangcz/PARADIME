# PARADIME Constitution

These are the non-negotiable rules of this repository. They apply to every
library, port, example, template and test firmware, on every target and
every RTOS. A change that breaks one of these rules is not accepted, however
convenient it looks.

Style and naming rules live in [docs/conventions.md](docs/conventions.md);
this file holds only the rules that are never traded off.

## 1. Static allocation only

All embedded code uses static allocation only. Every object, buffer, stack,
queue and RTOS control block is allocated at build time: as a `static` or
global variable, or as storage the caller provides. Nothing is allocated at
run time.

- No `malloc`, `calloc`, `realloc` or `free`, and no C library function that
  allocates behind the scenes (for example the newlib `printf` family or
  `strdup`).
- No RTOS heap. FreeRTOS builds set `configSUPPORT_DYNAMIC_ALLOCATION 0` and
  compile no `heap_x.c` file; objects are created with the `...Static` API
  (`xTaskCreateStatic`, `xSemaphoreCreateMutexStatic`, and so on). Zephyr
  builds set `CONFIG_HEAP_MEM_POOL_SIZE=0` and use statically defined
  objects (`K_THREAD_DEFINE`, `K_MUTEX_DEFINE`, and so on), never
  `k_malloc`.
- Ports and libraries never allocate on behalf of the caller. Variable-size
  storage is a caller-provided backing array passed to `_init`.
- Firmware builds should check this mechanically: the final image must not
  contain `malloc`, `free`, `_sbrk` or an RTOS heap allocator.

**Why:** memory use is fixed and visible in the linker map at build time,
with no fragmentation, no out-of-memory failure at run time and no
non-deterministic allocation timing. That's what safety-oriented embedded
code (for example IEC 60730) expects.

**Scope:** host-only code (unit tests, host tools) is exempt, because it
never runs on a target.
