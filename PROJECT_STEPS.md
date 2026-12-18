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
brew install --cask gcc-arm-embedded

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
    - STM32F4 Device Headers (STMicroelectronics/cmsis_device_f4)
        - Found at https://github.com/STMicroelectronics/cmsis-device-f4/blob/master/Include
        - stm32f446xx.h
        - stm32f4xx.h
        - system_stm32f4xx.h
    - ARM Core Headers (ARM-software/CMSIS_5)
        - Found at https://github.com/ARM-software/CMSIS_5/tree/develop/CMSIS/Core/Include
        - core_cm4.h
        - cmsis_compiler.h
        - cmsis_gcc.h
        - cmsis_version.h
        - mpu_armv7.h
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
    curl -fsSL "$ARM_BASE/mpu_armv7.h"      -o cmsis/mpu_armv7.h
    ```
- In stm32f4xx.h, uncomment the line with STM32F446xx to define the device.
### 3. Implement the Bare-Metal Boot Sequence
When the STM32F446RE is powered on or comes out of reset, it has no OS or runtime environment, and it has no initialized RAM. Before `main()` runs, the hardware and startup code must bridge the gap between non-volatile Flash memory and volatile SRAM. 
- Download the startup file for the STM32F446RE from the following source:
    - Found at https://github.com/STMicroelectronics/cmsis-device-f4/tree/master/Source/Templates/gcc
    - startup_stm32f446xx.s
    - system_stm32f4xx.c
- Get the linker script from a community repo: https://github.com/antongus/stm32-ld-scripts/tree/master
    - STM32F4XX.ld
        - Change `FLASH LENGTH = 1024K` to `FLASH LENGTH = 512K`
    - stm32.ld
        - Change `STACK_SIZE = 0x100` to `0x400`
        - Remove the `.ccram` section (the STM32F446RE does not support Core Coupled RAM)
        - In the `.text` section, add `KEEP(*(SORT_NONE(.init)))` and `KEEP(*(SORT_NONE(.fini)))` after the `. = ALIGN(4);` line.
- Place the files in the `startup` directory.

### 4. Create the Makefile & Test the Board
- Create the Makefile (called `Makefile`) in the root directory.
- The Makefile was generated using AI.
- Create the `.gitignore` file and add `build/` and `.vscode/` to it.
- Create a simple LED blinking program in the `app` directory (main.c).
    - The Makefile will have shortcuts. In this project, they are:
    - **To build**: Use `make clean && make`
    - **To flash**: Use `make flash`
- Verify the LED blinks.
- Note: the terminal might say "Unable to match requested speed." This is normal.

### 5. Set Up the Github Actions
- In the `.github/workflows` directory, create a `ci.yml` file.
- Use AI to generate the Github Actions pipeline. Use this prompt:
```plaintext
could you add an erase shortcut to the makefile? then could you add firmware, test, and misra .PHONY targets to the makefile for local dev and github actions CI? then, edit the ci.yml file for github actions
```
- Commit the changes and push them to Github.
- Go to the Github repo and click on the "Actions" tab. You should see the CI pipeline running.

### 6. Implement a Unit Testing Framework