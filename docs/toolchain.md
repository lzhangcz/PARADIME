# PARADIME Toolchain Setup

This page lists every tool a contributor needs to install, and the commands
to install them. A future `tools/install-dependencies.sh` script may
automate this; until it exists, this page is the source of truth.

## Host development (required today)

These are the only tools needed to build and test PARADIME on your own
machine right now: the portable core and the host GoogleTest suite.

- **git** — version control.
- **CMake 3.25 or newer** — configures and drives the build through the
  `host-dev` and `host-ci` presets.
- **A C/C++ compiler** — AppleClang on macOS, or clang or gcc on Linux.
- **clang-format 18 or newer** — enforces the formatting rules in
  [conventions.md](conventions.md).
- **gcovr** — coverage reporting; enforces the ≥ 90 % line-coverage gate on
  `core/`.
- **clang-tidy** — static analysis; runs during compilation under the
  `static-analysis` preset.
- **cppcheck** — a second static analyzer with portability checks for
  embedded C.

macOS:

    brew install cmake clang-format gcovr llvm cppcheck

clang-tidy lives in `$(brew --prefix llvm)/bin` (Homebrew's LLVM is
keg-only, so it is not linked onto `PATH`); pass it explicitly, e.g.
`cmake --preset static-analysis -DCMAKE_C_CLANG_TIDY=$(brew --prefix llvm)/bin/clang-tidy`.

Debian/Ubuntu:

    sudo apt-get install cmake clang-format-18 build-essential clang-tidy cppcheck

The Debian `gcovr` apt package is often stale; prefer `pipx install gcovr`.

## Cross-compilation (required for STM32G4)

To cross-compile for the Nucleo-G474RE board, install the Arm GNU toolchain:

- **Arm GNU toolchain** — provides `arm-none-eabi-gcc` and related binaries.

  macOS:

      brew install --cask gcc-arm-embedded

  Note: the installer package requires an administrator password. Alternatively,
  download the installer from [Arm's download page](https://developer.arm.com/downloads/-/gnu-toolchain-arm-none-eabi)
  and add the binary directory to your PATH.

  Linux: download the appropriate release from [Arm's download page](https://developer.arm.com/downloads/-/gnu-toolchain-arm-none-eabi)
  and add the binary directory to your PATH.

  Verify:

      arm-none-eabi-gcc --version

  The `stm32g4` preset automatically discovers the toolchain via CMake's cross-compilation file.

## Cross toolchains (needed for later milestones)

These are not needed for host development or STM32G4 cross-compilation, but
they are listed here now so nobody has to hunt for them when the C2000 port begins.

- **TI C2000 compiler (ti-cgt-c2000), version 25.11.1.LTS** — used for the
  C2000 port, where `char` is 16 bits.

  macOS arm64: download the installer archive from
  https://dr-download.ti.com/software-development/ide-configuration-compiler-or-debugger/MD-xqxJ05PLfM/25.11.1.LTS/ti_cgt_c2000_25.11.1.LTS_osx-arm64_installer.app.zip,
  unzip it, run the installer app, and then set the `TI_CGT_C2000_ROOT`
  environment variable to the directory where it was installed.

## Hardware-in-the-loop testing (later milestones)

Not needed yet — these support running the pytest-based hardware tests
against real boards once that work begins.

- **Python 3.10 or newer** — not needed yet; runs the hardware-in-the-loop
  test suite.
- **OpenOCD** — not needed yet; flashes and debugs the ARM targets.
- **TI UniFlash or dslite** — not needed yet; flashes and debugs the C2000
  targets.
