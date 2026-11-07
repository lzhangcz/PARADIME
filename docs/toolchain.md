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

    brew install git cmake clang-format gcovr llvm cppcheck

clang-tidy lives in `$(brew --prefix llvm)/bin` (Homebrew's LLVM is
keg-only, so it is not linked onto `PATH`); pass it explicitly, e.g.
`cmake --preset static-analysis -DCMAKE_C_CLANG_TIDY=$(brew --prefix llvm)/bin/clang-tidy`.

Debian/Ubuntu:

    sudo apt-get install git cmake clang-format-18 build-essential clang-tidy cppcheck

The Debian `gcovr` apt package is often stale; prefer `pipx install gcovr`.

## Cross-compilation (required for STM32G4)

To cross-compile for the B-G474E-DPOW1 Discovery kit, install the Arm GNU toolchain:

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

- **FreeRTOS kernel, V11.3.3** — used by the FreeRTOS template
  (`examples/b_g474e_dpow1/freertos_template`). Nothing to install: the
  `stm32g4` preset downloads this exact release from
  https://github.com/FreeRTOS/FreeRTOS-Kernel at configure time
  (`ports/freertos/CMakeLists.txt`), so the first configure needs network
  access. The sources land in `build/stm32g4/_deps/freertos_kernel-src`.

## Cross toolchains (needed for later milestones)

These are not needed for host development or STM32G4 cross-compilation, but
they are listed here now so nobody has to hunt for them when the C2000 port begins.

- **TI C2000 compiler (ti-cgt-c2000), version 25.11.1.LTS** — used for the
  C2000 port, where `char` is 16 bits. Any recent LTS build of the 25.11
  series works; the version below is the one the download link points to.

  macOS arm64: download the installer archive from
  https://dr-download.ti.com/software-development/ide-configuration-compiler-or-debugger/MD-xqxJ05PLfM/25.11.1.LTS/ti_cgt_c2000_25.11.1.LTS_osx-arm64_installer.app.zip,
  unzip it, and run the installer app. It installs into
  `/Applications/ti/ti-cgt-c2000_<version>` by default. Set the
  `TI_CGT_C2000_ROOT` environment variable to that directory, and verify
  the install by printing the compiler's version:

      "$TI_CGT_C2000_ROOT/bin/cl2000" --compiler_revision

  Note that the download server serves only the exact versions it
  publishes, so a link built for a version TI has retired returns 404;
  browse [TI's C2000 compiler downloads](https://www.ti.com/tool/C2000-CGT)
  if the link above stops resolving.

## Hardware-in-the-loop testing

These tools support `tests/hardware`, the pytest-based rig that talks to a
real board over its virtual serial port and runs the test-shell protocol
(ping, version, gpio, echo, timer, CRC-32).

- **Python 3.10 or newer, required** — the rig's client code uses the
  modern `X | None` union syntax in its type hints, which older
  interpreters cannot parse. Check your version with `python3 --version`
  before setting up the virtual environment.

Set up a dedicated virtual environment and install the rig's dependencies
into it — keep this separate from any environment used for other Python
work:

    python3 -m venv .venv-hardware
    .venv-hardware/bin/pip install -r tests/hardware/requirements.txt

Run the suite against a board:

    .venv-hardware/bin/python -m pytest tests/hardware --board b_g474e_dpow1

With no `--board` argument, or with the board unplugged, the tests that
need hardware skip cleanly instead of failing — only the host-only
wire-format tests run.

The B-G474E-DPOW1 needs no separate flashing tool: it enumerates as a USB
mass-storage volume, and the test rig flashes it by copying the firmware
image onto that volume, the same way `README.md` describes for `blinky`
and `uart_echo`. OpenOCD, TI UniFlash, or `dslite` are only needed for
boards that do not expose mass-storage programming, and are not required
for the work done so far.
