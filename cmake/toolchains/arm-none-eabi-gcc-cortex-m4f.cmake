# Cross toolchain: Arm GNU toolchain, Cortex-M4 with single-precision
# hardware floating point (STM32G4). Requires arm-none-eabi-gcc on PATH
# (macOS: brew install --cask gcc-arm-embedded).
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)
set(CMAKE_OBJCOPY arm-none-eabi-objcopy)
set(CMAKE_SIZE arm-none-eabi-size)

# Building a runnable executable at configure time would need a linker
# script; check the compiler with a static library instead.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

string(JOIN " " PARADIME_CORTEX_M4F_FLAGS
    -mcpu=cortex-m4
    -mthumb
    -mfpu=fpv4-sp-d16
    -mfloat-abi=hard
    -ffunction-sections
    -fdata-sections)

set(CMAKE_C_FLAGS_INIT "${PARADIME_CORTEX_M4F_FLAGS}")
set(CMAKE_ASM_FLAGS_INIT "${PARADIME_CORTEX_M4F_FLAGS}")
set(CMAKE_EXE_LINKER_FLAGS_INIT
    "${PARADIME_CORTEX_M4F_FLAGS} --specs=nano.specs --specs=nosys.specs -Wl,--gc-sections")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
