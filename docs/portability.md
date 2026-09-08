# PARADIME Portability

PARADIME is written to run unchanged on a machine where a byte is 16 bits.
TI C2000 devices are that machine: `CHAR_BIT` is 16, `uint8_t` does not
exist, and code that reinterprets memory through a byte pointer breaks
quietly. The rules contributors follow are in
[conventions.md](conventions.md); this page records how those rules are
enforced and what has actually been verified.

## The compile gate

The `c2000` preset builds `core` with the TI C2000 compiler:

    export TI_CGT_C2000_ROOT=/path/to/ti-cgt-c2000_<version>
    cmake --preset c2000
    cmake --build --preset c2000

Nothing is linked or flashed. The preset builds `libparadime_core.a` and
stops, because the portable core is the thing whose portability is in
question. `docs/toolchain.md` covers installing the compiler.

Continuous integration runs the same build as the `cross-c2000` job on every
pull request, so a change that only breaks the 16-bit-byte target is caught
before it merges.

## The portability contract

`core/include/paradime/portability.h` states, as compile-time assertions,
what portable code depends on: `paradime_octet_t` is unsigned, one octet
occupies exactly one addressable unit, an octet round-trips the value 0xFF,
and the checksum types are exactly 16 and 32 bits wide. Every one of these
properties is already guaranteed by conforming ISO C99 for any target that
has the types involved, so none of them can actually fail on a conforming
compiler — they are not a target-conformance check. What they do guard is
the `paradime_octet_t` typedef in `types.h`: if a future edit silently
widens it or makes it signed, the corresponding assertion fails to compile
immediately instead of the code quietly producing wrong checksums or
byte-stuffing output. `core/src/portability.c` exists solely to make every
toolchain compile these assertions, so that regression guard runs on the
host, on arm-none-eabi, and on the C2000 alike.

There is deliberately no assertion that a byte is at least 8 bits — ISO C99
§5.2.4.2.1 already guarantees `CHAR_BIT >= 8` for every conforming
implementation, and unlike the assertions above there is no typedef here
whose accidental change it would catch either. It would guard nothing.

## Measured type sizes on the C28x

Sizes are in addressable units, which are 16 bits wide on this target.

| Type | Units | Bits |
| --- | --- | --- |
| `char`, `short`, `int` | 1 | 16 |
| `long` | 2 | 32 |
| `long long` | 4 | 64 |
| `size_t`, `ptrdiff_t`, `void *` | 2 | 32 |
| `uint_least8_t` (`paradime_octet_t`) | 1 | 16 |
| `uintmax_t` | 4 | 64 |

Note that `sizeof` returns 1 for `char` here as it does everywhere, and that
`paradime_octet_t` occupies a full 16-bit word while holding a value no
larger than 0xFF. Both facts follow from the C standard; neither is
intuitive if you have only ever worked on 8-bit-byte machines.

## What the gate does not prove

The gate proves that the code compiles and that the stated assumptions hold
on the target. It does not prove that the code produces the same bytes
there. Compile-time assertions cannot check the run-time invariant that
octets taken off a wire stay masked to 0xFF — that is enforced by the
`& 0xFFU` masks in `crc.c`, `cobs.c`, and `frame.c`.

Establishing byte-level agreement needs real silicon: a checksum computed on
the host and on the target over the same input, compared. That is the
headline deliverable of the C2000 port milestone, which adds a driverlib
port, test-shell firmware, and the hardware-in-the-loop suite on an
F28P65x controlCARD.
