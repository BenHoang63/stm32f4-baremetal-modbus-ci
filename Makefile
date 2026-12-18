TARGET    := firmware
BUILD_DIR := build

# Toolchain
CC      := arm-none-eabi-gcc
OBJCOPY := arm-none-eabi-objcopy
SIZE    := arm-none-eabi-size
CXX     := g++

# Source files
C_SRCS := \
	$(wildcard app/*.c) \
	$(wildcard drivers/*.c) \
	$(wildcard devices/*.c) \
	$(wildcard middleware/*.c) \
	$(wildcard startup/*.c)

ASM_SRCS := \
	startup/startup_stm32f446xx.s

# Object & dependency files
OBJS := \
	$(patsubst %.c,$(BUILD_DIR)/%.o,$(C_SRCS)) \
	$(patsubst %.s,$(BUILD_DIR)/%.o,$(ASM_SRCS))
DEPS := $(OBJS:.o=.d)

# Include paths & defines
INCLUDES := -Icmsis -Iapp -Idrivers -Idevices -Imiddleware
DEFINES  := -DSTM32F446xx

# MCU flags (Cortex-M4 with hardware FPU)
MCU_FLAGS := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard

# Compiler flags
CFLAGS := $(MCU_FLAGS) $(DEFINES) $(INCLUDES) \
	-std=c11 -Og -g3 \
	-Wall -Wextra \
	-ffunction-sections -fdata-sections \
	-MMD -MP

ASFLAGS := $(MCU_FLAGS) -g3

# Linker flags
LDSCRIPT := startup/STM32F4XX.ld
LDFLAGS  := $(MCU_FLAGS) \
	-T$(LDSCRIPT) -Lstartup \
	--specs=nano.specs --specs=nosys.specs \
	-Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref \
	-Wl,--gc-sections

# Host unit test (CppUTest) configuration
TEST_SRCS := $(wildcard tests/*.cpp) $(wildcard tests/*.c)
TEST_BIN  := $(BUILD_DIR)/test_runner
UNAME_S   := $(shell uname -s)

ifeq ($(UNAME_S),Darwin)
  CPPUTEST_HOME ?= $(shell brew --prefix cpputest 2>/dev/null)
  CPPUTEST_INC  := $(if $(CPPUTEST_HOME),-I$(CPPUTEST_HOME)/include,)
  CPPUTEST_LIB  := $(if $(CPPUTEST_HOME),-L$(CPPUTEST_HOME)/lib,)
else
  CPPUTEST_INC  :=
  CPPUTEST_LIB  :=
endif

TEST_CXXFLAGS := -std=c++17 -g -Wall -Wextra -Iapp -Idrivers -Idevices -Imiddleware $(CPPUTEST_INC)
TEST_LDFLAGS  := $(CPPUTEST_LIB) -lCppUTest -lCppUTestExt

# Static analysis (Cppcheck + MISRA C:2012)
MISRA_DIRS  := app drivers devices middleware
MISRA_FLAGS := --addon=misra --enable=warning,style,performance,portability \
	--inline-suppr --suppress="*:cmsis/*" --error-exitcode=1 \
	-Icmsis -Iapp -Idrivers -Idevices -Imiddleware -DSTM32F446xx

# Default target
all: firmware

firmware: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).bin $(BUILD_DIR)/$(TARGET).hex
	$(SIZE) $(BUILD_DIR)/$(TARGET).elf

$(BUILD_DIR)/$(TARGET).elf: $(OBJS) $(LDSCRIPT)
	@mkdir -p $(dir $@)
	$(CC) $(OBJS) $(LDFLAGS) -o $@

$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/$(TARGET).hex: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@

flash: $(BUILD_DIR)/$(TARGET).elf
	openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program $< verify reset exit"

erase:
	openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "init; reset halt; flash erase_sector 0 0 last; reset; exit"

test:
ifeq ($(strip $(TEST_SRCS)),)
	@echo "No test files found in tests/ — skipping."
else
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(TEST_CXXFLAGS) $(TEST_SRCS) $(TEST_LDFLAGS) -o $(TEST_BIN)
	./$(TEST_BIN)
endif

misra:
	cppcheck $(MISRA_FLAGS) $(MISRA_DIRS)

clean:
	rm -rf $(BUILD_DIR)

-include $(DEPS)

.PHONY: all firmware flash erase test misra clean
