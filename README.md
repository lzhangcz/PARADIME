# PARADIME

**P**ortable **A**rchitecture for **R**eal-time **A**pplications, **D**rivers,
**I**nterfaces, and **M**odular **E**mbedded-systems

A portable, object-oriented embedded C framework: strict C17 (C11 on the TI C2000), no heap, no
invented acronyms, tested on the host with GoogleTest and on real hardware
with pytest. Designed to run unchanged on ARM Cortex-M, Cortex-R, and TI
C2000 (where `char` is 16 bits — the ultimate portability test).

## Status

Early development. Working today, built and tested on the host: the portable
core (ring buffer, intrusive list, CRC, timers, scheduler, operating-system
seams), monitoring checks with trip timing, a flat state machine, a
CRC-validated framed transport, the frozen hardware-interface headers, and
a posix port running a monitor demo. Also: the STM32G4 port with blinky and
uart_echo firmware for the B-G474E-DPOW1 Discovery kit, cross-compiled by the
stm32g4 preset, plus a test-shell firmware and a pytest-based hardware test rig that
drives it over the board's serial port to check framing, timing, and CRC-32
against real hardware. Continuous integration enforces formatting, static
analysis, and a ninety percent line-coverage gate. The portable core is also
compile-gated against the TI C2000 compiler, where a byte is 16 bits, so the
portability claim is checked by a compiler rather than asserted in a
comment.

## Quick start (host)

Requires CMake ≥ 3.25 and a C/C++ compiler.

    cmake --preset host-dev
    cmake --build --preset host-dev
    ctest --preset host-dev

## Running on hardware (B-G474E-DPOW1 Discovery kit)

    cmake --preset stm32g4
    cmake --build --preset stm32g4

Flashing: the board enumerates as a USB mass-storage drive named DIS_G474RE;
copy `build/stm32g4/examples/b_g474e_dpow1/blinky/blinky.bin` onto it and the
board programs itself and resets. The blue LED (LD2) toggles every half
second, blinking once per second.

For `uart_echo.bin`, connect a serial terminal to the board's virtual COM
port at 115200 (for example `screen /dev/tty.usbmodem* 115200`) and type —
every character comes back.

To run the hardware-in-the-loop pytest suite against a board flashed with
`build/stm32g4/tests/hardware/firmware/test_shell/test_shell.bin` (the rig
flashes it for you unless `--no-flash` is given), set up a virtual environment and install its dependencies:

    python3 -m venv .venv-hardware && .venv-hardware/bin/pip install -r tests/hardware/requirements.txt

then run it:

    .venv-hardware/bin/python -m pytest tests/hardware --board b_g474e_dpow1

## Design

- [Architecture](docs/architecture.md)
- [Coding conventions](docs/conventions.md)
- [Portability](docs/portability.md)
- [Toolchain setup](docs/toolchain.md)

## License

MIT — see [LICENSE](LICENSE).
