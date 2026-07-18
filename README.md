# PARADIME

**P**ortable **A**rchitecture for **R**eal-time **A**pplications, **D**rivers,
**I**nterfaces, and **M**odular **E**mbedded-systems

A portable, object-oriented embedded C framework: strict C99, no heap, no
invented acronyms, tested on the host with GoogleTest and on real hardware
with pytest. Designed to run unchanged on ARM Cortex-M, Cortex-R, and TI
C2000 (where `char` is 16 bits — the ultimate portability test).

## Status

Early development. Working today: the portable core skeleton and the ring
buffer module, built and tested on the host.

## Quick start (host)

Requires CMake ≥ 3.25 and a C/C++ compiler.

    cmake --preset host-dev
    cmake --build --preset host-dev
    ctest --preset host-dev

## Design

- [Framework design](docs/superpowers/specs/2026-07-18-paradime-framework-design.md)
- [Coding conventions](docs/conventions.md)
- [Toolchain setup](docs/toolchain.md)

## License

MIT — see [LICENSE](LICENSE).
