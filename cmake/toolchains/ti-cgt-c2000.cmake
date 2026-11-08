# Cross toolchain: TI C2000 code generation tools (cl2000), C28x.
#
# This is a compile-only portability gate. It builds paradime_core so that a
# machine where CHAR_BIT is 16 is exercised on every build. No linker command
# file exists yet, so nothing is linked into an executable here; the C2000
# port and its firmware arrive in milestone 6b.
#
# Requires the compiler installation root in TI_CGT_C2000_ROOT, as either a
# cache variable or an environment variable, for example
# /Applications/ti/ti-cgt-c2000_25.11.0.LTS. Discovery is deliberately
# version-agnostic: development machines and continuous integration run
# different releases. See docs/toolchain.md for the download.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR c28x)

if(NOT TI_CGT_C2000_ROOT AND DEFINED ENV{TI_CGT_C2000_ROOT})
    set(TI_CGT_C2000_ROOT "$ENV{TI_CGT_C2000_ROOT}")
endif()

if(NOT TI_CGT_C2000_ROOT)
    message(
        FATAL_ERROR
            "TI_CGT_C2000_ROOT is not set. Point it at the TI C2000 compiler "
            "installation, for example -DTI_CGT_C2000_ROOT=/Applications/ti/"
            "ti-cgt-c2000_25.11.0.LTS, or set the environment variable of the "
            "same name. See docs/toolchain.md.")
endif()

set(TI_CGT_C2000_ROOT
    "${TI_CGT_C2000_ROOT}"
    CACHE PATH "TI C2000 compiler installation root")

foreach(paradime_required_tool IN ITEMS cl2000 ar2000)
    if(NOT EXISTS "${TI_CGT_C2000_ROOT}/bin/${paradime_required_tool}")
        message(
            FATAL_ERROR
                "TI_CGT_C2000_ROOT is set to ${TI_CGT_C2000_ROOT}, but "
                "bin/${paradime_required_tool} is not there. Check the path.")
    endif()
endforeach()

# CMake's compiler ABI detection runs a nested try_compile() in its own
# isolated scratch cache, which does not inherit the outer project's cache
# variables (only OS environment variables cross into it). Without this,
# a TI_CGT_C2000_ROOT value supplied only via -D on the command line would
# not reach that nested configure, this guard would re-fire from inside the
# scratch project, and configure would abort with a confusing wrapped error
# instead of the clean message above.
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES TI_CGT_C2000_ROOT)

set(CMAKE_C_COMPILER "${TI_CGT_C2000_ROOT}/bin/cl2000")
set(CMAKE_AR "${TI_CGT_C2000_ROOT}/bin/ar2000")

# -v28 selects the C28x instruction set. --c11 is the newest standard this
# compiler offers (it has no C17 mode), so the top-level CMakeLists.txt sets
# PARADIME_C_STANDARD to 11 for it while every other toolchain builds C17.
# --c11 is stated explicitly here as well as through the targets'
# C_STANDARD / C_STANDARD_REQUIRED ON (which is what actually turns a
# missing dialect into a hard configure error). The flag is consequently redundant for this target and
# is passed twice on the command line, which is harmless; it is kept so this
# toolchain file compiles C11 correctly even for a target that does not set
# C_STANDARD.
set(CMAKE_C_FLAGS_INIT "-v28 --c11")

# The compiler does not put its own headers on the include path by default,
# so limits.h and stdint.h would not be found without this.
set(CMAKE_C_STANDARD_INCLUDE_DIRECTORIES "${TI_CGT_C2000_ROOT}/include")

# Building a runnable executable at configure time would need a linker
# command file; check the compiler with a static library instead.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
