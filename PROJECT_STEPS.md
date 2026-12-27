# Project Steps
This is the step-by-step guide used to complete this project.

## References
- STM32F446RE Datasheet: https://www.st.com/resource/en/datasheet/stm32f446mc.pdf
- LSM6DS3 Datasheet: https://www.scribd.com/document/603653398/LSM6DS3-datasheet
- W25Q128 Datasheet: https://www.mouser.com/datasheet/2/949/Winbond_Electronics_Corporation_09_06_2024_W25Q128-3501276.pdf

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

### 6. Implement the Bare-Metal SPI Driver
The bus/peripheral driver (in this case, the SPI driver) is the code that configures the SPI bus and moves bytes back and forth over the wires.
- First, we focus on the breakout board (the accelerometer/gyroscope). We will dedicate the `SPI1` bus for this board. 
    - Refer the STM32F446 datasheet. Look under the Alternate Functions table for "SPI1". All the pins we need are in that column. 
    - SPI1 Pins:
        ```plaintext
        SPI1_SCK  -> PB3
        SPI1_MISO -> PA6
        SPI1_MOSI -> PA7
        SPI1_CS   -> PB6 (we can use whatever GPIO for CS)
        ```
- In the `drivers` folder, create `spi.h` and `spi.c`.
    - We need 4 functions:
        ```c
        void SPI1_init(void);
        void SPI1_cs_high(void);
        void SPI1_cs_low(void);
        uint8_t SPI1_transfer(uint8_t tx_byte); // we will implement this later
        ```
    - In `spi.h`, use `#include <stdint.h>` and define the functions above.
    - In `spi.c`, we follow the steps:
        1. Implement `SPI1_cs_high()` and `SPI1_cs_low()`. Use BSRR to set (high) and reset (low) our chosen CS pin PB6.
        2. Implement `SPI1_init()`.
            - Enable RCC clocks.
                - SPI1 clock is in APB2 bus
                - GPIOA and GPIOB clocks are in AHB1 bus
            - Configure the CS pin PB6.
                - Since CS is active LOW, we run `SPI1_cs_high()` first, so the breakout board is initialized as inactive. 
                - Set the `MODER` to output mode (`01`).
                - Set the `OTYPER` to push-pull (`0`).
                - Set the `OSPEEDR` to high speed (`11`).
            - Configure the remaining (SCK, MISO, MOSI) SPI1 pins.
                - Set the `MODER` of the pins to alternate function mode (`10`).
                - Set the `OSPEEDR` of the pins to high speed (`11`).
                - Set the `AFR[0]` for the pins to `0101`. (SPI1 alternate function).
            - Configure the SPI1 bus itself.
                - Fully clear the `CR1` register first to ensure a known state.
                - Set the master bit `MSTR`. The master bit controls the SPI bus (it drives SCK).
                - Set `CPOL` and `CPHA` bits. 
                - Set the Baud Rate Prescaler to `011`, using bits `BR0` and `BR1`. 
                    $$f_{SCK} = \frac{f_{\text{APB2}}}{2^{BR+1}}$$
                - Set the `SSM` and `SSI` bits. These tell the SPI that there is only one master on the bus (two would mean we are using 2 or more STM32s on the same SPI bus)
                - Enable the SPI bus by setting `SPE`.
        3. Implement `SPI1_transfer()`.
            - We focus on reading from the SPI's Status Register `SR` and writing to the SPI's Data Register `DR`.
            
                | Bit/Flag | Bit Name          | Description                                                                   |
                | :------: | :---------------: | :---------------------------------------------------------------------------- |
                | TXE      | Transmit Empty    | Becomes HIGH when the transmit buffer is empty and ready to receive new data. |
                | RXNE     | Receive Not Empty | Becomes HIGH when the receive buffer is not empty and contains received data. |
                | BSY      | Busy              | Becomes HIGH when the SPI bus is busy.                                        |

            - Use a while loop to wait for the `TXE` flag to raise.
            - Once `TXE` is raised, write the data to `DR`.
            - Use a while loop to wait for the `RXNE` flag to be raised.
            - Once `RXNE` is raised, read the data from `DR`.
            - Use a while loop to wait for the `BSY` flag to be cleared, then return the received byte.

### 7. Implement the LSM6DS3 Breakout Driver
- In the `drivers` folder, create `lsm6ds3.h` and `lsm6ds3.c`.
- First, we build the WHO_AM_I functions.
    - In `lsm6ds3.h`, use `#include <stdint.h>` and define the values & functions below:
        ```c
        #define LSM6DS3_REG_WHOAMI 0x0FU
        #define LSM6DS3_WHOAMI 0x69U
        uint8_t lsm6ds3_read_reg(uint8_t reg_addr);
        uint8_t lsm6ds3_read_whoami(void);
        ```
    - In `lsm6ds3.c`, we follow the steps:
        1. Implement `lsm6ds3_read_reg()`. 
            - Prepare our txbyte as `reg_addr` | 0x80. (MSB = 1 for reading)
            - Call `SPI1_cs_low` to activate the sensor.
            - Call `SPI1_transfer(txbyte)` to send the register address.
            - Call `SPI1_transfer(0x00)` to receive the actual value from the register.
            - Call `SPI1_cs_high` to deactivate the sensor.
            - Return the received byte.
        2. Implement `lsm6ds3_read_whoami()`.
            - Call and return the `lsm6ds3_read_reg()` function with the `WHOAMI` register address.
- Next, we build the data control functions.
    - The LSM6DS3 has 3 control registers and 2 output registers we look at (these can be found on the datasheet):

        | Register               | Description                    | Address        |
        | --------------------   | ------------------------------ | -------------- |
        | CTRL1_XL               | Accelerometer Control Register | 0x10           |
        | CTRL2_G                | Gyroscope Control Register     | 0x11           |
        | CTRL3_C                | Control Register 3             | 0x12           |
        | OUTX_L_G to OUTZ_H_G   | Gyroscope Data                 | 0x22 to 0x27   |
        | OUTX_L_XL to OUTZ_H_XL | Accelerometer Data             | 0x28 to 0x2D   |

    - In `lsm6ds3.h`, add our new functions and a struct to hold the data:
        ```c
        typedef struct {
            int16_t x;
            int16_t y;
            int16_t z;
        } lsm6ds3_vec3_t;

        void lsm6ds3_write_reg(uint8_t reg_addr, uint8_t value);
        void lsm6ds3_read_regs(uint8_t start_addr, uint8_t *buffer, uint8_t length);

        void lsm6ds3_init(void);
        void lsm6ds3_read_accel(lsm6ds3_vec3_t *out);
        void lsm6ds3_read_gyro(lsm6ds3_vec3_t *out);
        ```
    - In `lsm6ds3.c`, we follow the steps:
        1. Implement `lsm6ds3_write_reg()`.
            - Similar to `lsm6ds3_read_reg()`, but the MSB is bit masked to 0.
        2. Implement `lsm6ds3_read_regs()`. This one will read a range of registers as a "burst".
            - Similar to `lsm6ds3_read_reg()`, but we read multiple times to fill the `buffer`.
            - The `IF_INC` bit in `CTRL3_C` register (which is set in `lsm6ds3_init()`) allows us to read multiple registers sequentially, so we don't have to manually increment the register address in the loop.
        3. Implement `lsm6ds3_init()`.
            - For the `CTRL1_XL` register:
                - Set the `ODR` bits to 104 Hz. We check the value in the datasheet. For 104 Hz, the `ODR` field should be `0b0100`.
                - Set the `FS` bits to ±2 g. We check the value in the datasheet, so the field should be `0b00`.
            - For the `CTRL2_G` register:
                - Set the `ODR` bits to 104 Hz. We check the value in the datasheet. For 104 Hz, the `ODR` field should be `0b0100`.
                - Set the `FS` bits to ±250 dps. We check the value in the datasheet, so the field should be `0b00`.
            - For the `CTRL3_C` register, set the `IF_INC` and `BDU` bits.
        4. Create a static helper function `combine_bytes(uint8_t lsb, uint8_t msb)` that combines two bytes into a 16-bit integer.
        5. Implement `lsm6ds3_read_accel()` and `lsm6ds3_read_gyro()`. In both of these functions, we first call `lsm6ds3_read_regs()` to read the accelerometer/gyroscope data, and then use the helper function to combine the bytes into a 16-bit integer.
            - Create a buffer of 6 bytes.
            - Call `lsm6ds3_read_regs()` to read the accelerometer/gyroscope data.
            - For each axis, use the helper function to combine the bytes into a 16-bit integer.
            - Store the data in the `out` struct.

### 8. Implement the W25Q128 Breakout Driver
- Add to the SPI driver.
    - In `spi.h`, add everything we have for SPI1, but for `SPI2`.
        ```c
        void SPI2_init(void);
        void SPI2_cs_high(void);
        void SPI2_cs_low(void);
        uint8_t SPI2_transfer(uint8_t txbyte);
        ```
    - In `spi.c`, implement the functions for SPI2. Follow the same steps as SPI1, but this time with different pins.
        - For `SPI2_init()`, we don't need to set `CPOL` or `CPHA` because the W25Q128 expects those two bits to be 0.
- In the `drivers` folder, create `w25q128.h` and `w25q128.c`.
- In `w25q128.h`, define the functions:
    ```c
    uint32_t w25q128_read_jedec_id(void);
    uint8_t  w25q128_read_status_reg1(void);
    void     w25q128_wait_busy(void);
    void     w25q128_write_enable(void);

    void     w25q128_read_data(uint32_t addr, uint8_t *buf, uint32_t len);
    void     w25q128_sector_erase_4k(uint32_t addr);
    void     w25q128_page_program(uint32_t addr, const uint8_t *data, uint16_t len);
    ```
- Build the JEDEC ID function. 
    - JEDEC is an industry standard, 3-byte code that tells us the manufacturer, the memory type, and the memory capacity.
    - Although not necessary, we create a function `w25q128_read_jedec_id()` that reads the JEDEC ID of the chip.
    - Similar process to `lsm6ds3_read_reg()`, but for `txbyte`, we use the W25Q128's JEDEC ID register address `0x9F` (this number found in W25Q128 datasheet, Instruction Set Table)
- Implement the data control functions.
    - For the W25Q128, there are 5 essential operations:
        1. Read Status
        2. Write Enable
        3. Sector Erase
        4. Page Program
        5. Read Data
    - Implement a helper function `static void w25q128_send_addr24(uint32_t addr)` that sends a desired 24-bit address (we use a 32-bit int just to be safe) to the W25Q128.
        - This function assumes CS is already set low, and that it will be set high after running.
        - Use `SPI2_transfer()` to send the first 8 most-significant bits of the address, then the next 8, then the final 8.
    - Implement `w25q128_read_status_reg1()`.
        - Enable the chip, send the status register 1 address (`0x05` according to the datasheet), read the value, and disable the chip.
    - Implement `w25q128_wait_busy()`.
        - Wait until `w25q128_read_status_reg1()` returns a value where the BUSY bit (the LSB) is 0.
    - Implement `w25q128_write_enable()`.
        - Enable the chip, send the write enable instruction (`0x06` according to the datasheet), and disable the chip.
    - Implement `w25q128_read_data()`.
        - Enable the chip, send the read enable instruction (`0x03` according to the datasheet), and send the 24-bit address (using the helper function)
        - For each byte requested, call `SPI2_transfer(0x00)` and store the result in the `buf`.
        - Disable the chip.
    - Implement `w25q128_sector_erase_4k()`.
        - A sector is 4kB.
        - Call the write enable function, then enable the chip and send the sector erase instruction (`0x20` according to the datasheet). Then send the 24-bit address.
        - Disable the chip, then wait until the chip is not busy.
    - Implement `w25q128_page_program()`.
        - A page is 256 bytes.
        - Return if `len` is not in [1, 256].
        - Otherwise, call the write enable function, then enable the chip and send the page program instruction (`0x02` according to the datasheet). Then send the 24-bit address.
        - For each byte in the `data` array, send it using `SPI2_transfer()`.
        - Disable the chip, then wait until the chip is not busy.

    