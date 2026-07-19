# PARADIME Architecture

PARADIME is organized as strict one-way layers. Nothing lower ever includes
anything higher, and `core/` never includes anything outside itself.

    examples/        applications wiring everything together
        │
    ports/           implement the hardware and operating-system interfaces
        │            (posix today; STM32G4 and C2000 F28P65x planned)
        │
    core/            100 % portable C99 — the framework itself

## Core layout

| Directory | Contents |
|---|---|
| `paradime/` (root headers) | types (octet, container-of, static assert), error enum, assert, version |
| `paradime/utility/` | ring buffer, intrusive list, CRC, timers, runnable, scheduler |
| `paradime/monitoring/` | check interface, max/min/band checks, check group |
| `paradime/state_machine/` | flat state machine |
| `paradime/communication/` | COBS, framed transport (CRC-validated, streaming decoder) |
| `paradime/hardware/` | interface headers only: tick, gpio, uart, pwm, adc, flash |
| `paradime/os/` | critical section and mutex seams with bare-metal defaults |

## The two interface idioms

Single-method behavior is a fat pointer: `{void *context; void (*run)(void *context);}`.
Multi-method interfaces are a context pointer plus a `const` operations
table that lives in read-only memory, called through asserting static-inline
wrappers. Ports implement operations tables; core code never touches a
register.

## Hardware interfaces are frozen contracts

The six headers under `paradime/hardware/` were reviewed against the two
initial targets (STM32G474 reference manual RM0440; TMS320F28P65x technical
reference manual and datasheet) before being frozen:

- **flash** is octet-denominated everywhere because C2000 addresses 16-bit
  words (the datasheet says "1K x 16"); both targets share 2 KB erase units
  and 64-bit write units, exposed as geometry queries, and each write unit
  may be programmed only once per erase cycle (an F28P65x hardware rule
  adopted as the portable contract).
- **uart** is non-blocking with written/read counts, mapping directly onto
  FIFO fill levels (SCI TXFFST/RXFFST, USART flags).
- **adc** returns raw counts plus a full-scale query (12- or 16-bit).
- **pwm** takes a normalized 0..0xFFFF duty; the port converts to counts.
  High-resolution extensions stay port-specific.
- **gpio** is one pin per instance; ports must use atomic set/clear/toggle
  registers (on C2000, never read-modify-write GPyDAT).

## Time

A tick is an abstract, wrapping, monotonically increasing 32-bit count from
`paradime_tick_t`. Every consumer computes only unsigned differences, which
stay exact across the wrap; the scheduler additionally bounds periods to
half the counter range so its due check is unambiguous. Tests drive time
through a manually advanced fake tick, so all timing behavior is
deterministic on the host.

## Error philosophy

Contract violations (null pointers, misuse) hit `PARADIME_ASSERT`, whose
handler never returns and is overridable at link time. Runtime conditions
(full, empty, out of range, checksum mismatch) return `paradime_error_t`.
No heap exists anywhere in core; every object is caller-allocated with an
`_init` constructor whose first parameter is always `me`.

## Testing

Every core module is developed test-first with GoogleTest on the host.
Hardware dependencies are faked with test-owned operations tables (no
mocking framework). Coverage is gated at ninety percent in continuous
integration; clang-tidy (with naming enforcement), cppcheck, clang-format,
and a `uint8_t` ban guard the conventions. Hardware-in-the-loop testing
with pytest arrives with the first board port.
