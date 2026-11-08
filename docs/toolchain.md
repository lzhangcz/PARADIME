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

## Zephyr (for the Zephyr template)

The Zephyr template (`examples/b_g474e_dpow1/zephyr_template`) is built
with Zephyr's own tools, not with this repository's CMake presets. It needs:

- **west** — Zephyr's tool for fetching sources and building.
- **Zephyr 4.4.2** with the `cmsis`, `cmsis_6` and `hal_stm32` modules —
  pinned in `west.yml` at the repository root.
- **Zephyr SDK 1.0.1** (the version named in `zephyr/SDK_VERSION` of that
  release), with only the Arm toolchain (`arm-zephyr-eabi`).
- **Python 3.10 or newer** for west and Zephyr's build scripts. Use 3.14 on
  macOS: some of the Python packages Zephyr 4.4 needs may not support 3.15
  yet.
- CMake, Ninja and the device tree compiler (`brew install cmake ninja dtc`).

### Why the workspace is not next to the repository

west keeps its downloads (`.west/`, `zephyr/`, `modules/`) in a *workspace*
folder: by default the folder *above* the manifest repository. For this
checkout that is `~/Documents/Workspace`, which holds unrelated projects, so
the workspace lives in a dedicated folder instead and only borrows this
repository's `west.yml` through a symbolic link. Updating the pinned
version in `west.yml` therefore updates the workspace on the next
`west update`.

    ~/zephyr-workspaces/paradime/
      manifest/west.yml -> <this repository>/west.yml
      .venv/            Python environment for west and Zephyr's scripts
      .west/ zephyr/ modules/                (created by west)

### One-time setup (macOS)

This takes about 3 GB of disk: about 1.7 GB for the workspace (Zephyr
plus the three modules) and 1.4 GB for the SDK in `~/zephyr-sdk-1.0.1`.
Replace `<repo>` with the path of this checkout.

    brew install cmake ninja dtc python@3.14
    mkdir -p ~/zephyr-workspaces/paradime/manifest
    ln -s <repo>/west.yml ~/zephyr-workspaces/paradime/manifest/west.yml
    cd ~/zephyr-workspaces/paradime
    python3.14 -m venv .venv
    source .venv/bin/activate
    pip install west
    west init -l manifest
    west update --narrow -o=--depth=1
    west packages pip --install
    west sdk install --version 1.0.1 --gnu-toolchains arm-zephyr-eabi

`west update --narrow -o=--depth=1` fetches only the pinned revisions, with
no history, which keeps the download small. `west packages pip --install`
installs the Python packages the pinned Zephyr release lists.
`west sdk install` puts the SDK under your home folder and registers it so
Zephyr's build finds it.

### Building and flashing

Activate the environment, then build from inside the workspace (west
finds the Zephyr tree from the current folder). The build output goes to
this repository's git-ignored `build/` folder:

    cd ~/zephyr-workspaces/paradime && source .venv/bin/activate
    west build -b b_g474e_dpow1 -d <repo>/build/zephyr_template \
        <repo>/examples/b_g474e_dpow1/zephyr_template

Add `-p always` for a clean rebuild. To flash, copy
`<repo>/build/zephyr_template/zephyr/zephyr.bin` onto the board's
`DIS_G474RE` USB drive, the same way as the other firmware images.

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
