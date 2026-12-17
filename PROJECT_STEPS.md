# Project Steps
This is the step-by-step guide used to complete this project.

## Software
The IDE used is Antigravity, and the extensions used are:
- clangd
- Cortex-Debug
- Makefile Tools

## Hardware
- Nucleo-F466RE Board
- LSM6DS3 Accelerometer/Gyroscope Breakout Board
- W25Q128 NOR Flash Memory Chip Module 128Mbit (16MB)
- Waveshare Dual-Channel RS485 Module

## Steps
### 1. Install the MacOS Toolchain via Homebrew.
```bash
# 1. ARM bare-metal GCC toolchain + OpenOCD flashing tool
brew install arm-none-eabi-gcc openocd

# 2. Static analysis (MISRA C) + CppUTest host framework
brew install cppcheck cpputest

# 3. Renode emulator + Robot Framework test runner
brew install renode/tap/renode

# 4. Verify Installation
arm-none-eabi-gcc --version
cppcheck --version
renode --version
```

### 2. Scaffold the Directory Structure & CMSIS Headers
- Create and clone an empty Github Repo
- Run the following:
    ```bash
    mkdir -p .github/workflows cmsis startup drivers devices middleware app tests emulation
    ```
- Download the CMSIS device headers from STMicroelectronics open-source repository:
    - ARM Core Headers (ARM-software/CMSIS_5)
        - Found at https://github.com/ARM-software/CMSIS_5/tree/main/CMSIS/Core/Include
        - core_cm4.h
        - cmsis_compiler.h
        - cmsis_gcc.h
        - cmsis_version.h
    - STM32F4 Device Headers (STMicroelectronics/cmsis_device_f4)
        - Found at https://github.com/STMicroelectronics/cmsis-device-f4/blob/master/Include
        - stm32f446xx.h
        - stm32f4xx.h
        - system_stm32f4xx.h
- These downloads can be done in the terminal using the following commands:
    ```bash
    # 1. STMicroelectronics STM32F446RE device headers
    ST_BASE="https://raw.githubusercontent.com/STMicroelectronics/cmsis-device-f4/master/Include"
    curl -fsSL "$ST_BASE/stm32f446xx.h"    -o cmsis/stm32f446xx.h
    curl -fsSL "$ST_BASE/stm32f4xx.h"      -o cmsis/stm32f4xx.h
    curl -fsSL "$ST_BASE/system_stm32f4xx.h" -o cmsis/system_stm32f4xx.h

    # 2. Arm Cortex-M4 core headers
    ARM_BASE="https://raw.githubusercontent.com/ARM-software/CMSIS_5/develop/CMSIS/Core/Include"
    curl -fsSL "$ARM_BASE/core_cm4.h"       -o cmsis/core_cm4.h
    curl -fsSL "$ARM_BASE/cmsis_compiler.h" -o cmsis/cmsis_compiler.h
    curl -fsSL "$ARM_BASE/cmsis_gcc.h"      -o cmsis/cmsis_gcc.h
    curl -fsSL "$ARM_BASE/cmsis_version.h"  -o cmsis/cmsis_version.h
    ```
### 3. Implement the Bare-Metal Boot Sequence
When the STM32F446RE is powered on or comes out of reset, it has no OS or runtime environment, and it has no initialized RAM. Before `main()` runs, the hardware and startup code must bridge the gap between non-volatile Flash memory and volatile SRAM. 
