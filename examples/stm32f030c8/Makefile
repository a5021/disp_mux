TARGET = project

# Use a separate build directory and flags for `make debug` so objects
# from release and debug builds are never mixed.
ifeq ($(filter debug,$(MAKECMDGOALS)),debug)
  BUILD_DIR = build-debug
  OPT = -O0 -g3 -gdwarf-4
  MODE_DEFS = -DUSE_SWD=1 -DDEBUG
else
  BUILD_DIR = build
  OPT = -O3 -g0 -flto
  MODE_DEFS = -DNDEBUG
endif

# Firmware version from git (tag + commits + hash + dirty); override with make FW_VERSION=...
FW_VERSION ?= $(shell git describe --tags --dirty --always)
ifeq ($(strip $(FW_VERSION)),)
  FW_VERSION := unknown
endif

SRC = src/main.c src/board_display.c ../../src/disp_mux.c src/system_stm32f0xx.c
ASM = src/startup_stm32f030x8.s
LDS = STM32F030C8Tx_FLASH.ld
MCU = -mcpu=cortex-m0 -mthumb
DEF = -DSTM32F030x8
INC = -Iinc -Iinc/CMSIS -I../../inc

ifdef GCC_PATH
  TOOLCHAIN = $(GCC_PATH)/arm-none-eabi-
else
  TOOLCHAIN = arm-none-eabi-
endif

CC = $(TOOLCHAIN)gcc
AS = $(TOOLCHAIN)gcc -x assembler-with-cpp
CP = $(TOOLCHAIN)objcopy
SZ = $(TOOLCHAIN)size

HEX = $(CP) -O ihex
BIN = $(CP) -O binary -S

FLAG = $(MCU) $(DEF) $(INC) -Wall -Werror -Wextra -Wpedantic -fdata-sections -ffunction-sections $(MODE_DEFS)
FLAG += -DFW_VERSION=\"$(FW_VERSION)\"
JLINK_FLAGS = -openprj./stm32f030c8.jflash -open$(BUILD_DIR)/$(TARGET).hex -auto -exit -jflashlog./jflash.log

ifeq ($(OS), Windows_NT)
    STLINK = ST-LINK_CLI.exe
    STLINK_FLAGS = -c UR -V -P $(BUILD_DIR)/$(TARGET).hex -HardRst -Run
    JLINK = JFlash.exe
else
    STLINK = st-flash
    STLINK_FLAGS = --reset --format ihex write $(BUILD_DIR)/$(TARGET).hex
    JLINK = JFlashExe
endif

FLAG += -MMD -MP -MF $(@:%.o=%.d)

LIB = -lc -lm -lnosys
LDFLAGS = $(MCU) -specs=nano.specs -nostartfiles -T$(LDS) $(LIB) -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections

.PHONY: all print-version clean
all: print-version $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin

print-version:
	@echo "Firmware version: $(FW_VERSION)"

OBJ = $(addprefix $(BUILD_DIR)/,$(notdir $(SRC:.c=.o)))
vpath %.c $(sort $(dir $(SRC)))

OBJ += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM:.s=.o)))
vpath %.s $(sort $(dir $(ASM)))

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR)
	$(CC) -c $(FLAG) $(OPT) $(EXT) $< -o $@

$(BUILD_DIR)/%.o: %.s Makefile | $(BUILD_DIR)
	$(AS) -c $(FLAG) $(OPT) $(EXT) -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.c=.lst)) $< -o $@

# Rebuild main.o on every make so FW_VERSION follows git describe.
$(BUILD_DIR)/main.o: FORCE
.PHONY: FORCE
FORCE:

$(BUILD_DIR)/$(TARGET).elf: $(OBJ) Makefile
	$(CC) $(OBJ) $(LDFLAGS) $(OPT) $(EXT) -o $@
	$(SZ) $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(HEX) $< $@

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(BIN) $< $@

$(BUILD_DIR):
	mkdir $@

debug: all

# Display compiler version information.
gccversion :
	@$(CC) --version

# Program the device.
program: $(BUILD_DIR)/$(TARGET).hex
	$(STLINK) $(STLINK_FLAGS)

# Program the device using jlink.
jprogram: $(BUILD_DIR)/$(TARGET).hex
	$(JLINK) $(JLINK_FLAGS)

clean:
	rm -fR build build-debug

-include $(wildcard $(BUILD_DIR)/*.d)

# *** EOF ***
