# Makefile for ARM Cortex-M7 (S32K3X8) using NXP arm-none-eabi toolchain

# FreeRTOS and demo directories
KERNEL_DIR       := ../FreeRTOS
KERNEL_PORT_DIR  := $(KERNEL_DIR)/portable/GCC/ARM_CM4F
DEMO_PROJECT     := .  # demo source folder: main.c, startup.c, uart.c, dma.c, mpu.c
OUTPUT_DIR       := ./Output
DEMO_NAME        := demo
ELF              := $(OUTPUT_DIR)/$(DEMO_NAME).elf
MAP              := $(OUTPUT_DIR)/$(DEMO_NAME).map
BIN              := $(OUTPUT_DIR)/$(DEMO_NAME).bin

# Toolchain prefix (ensure arm-none-eabi- is in PATH or specify full path)
CROSS_COMPILE    ?= arm-none-eabi-
CC               := $(CROSS_COMPILE)gcc
OBJCOPY          := $(CROSS_COMPILE)objcopy
SIZE             := $(CROSS_COMPILE)size
GDB              := $(CROSS_COMPILE)gdb

# CPU and FPU settings
CPU              := cortex-m7
FPU              := fpv5-d16
FLOAT_ABI        := hard
THUMB_FLAGS      := -mthumb -mcpu=$(CPU) -mfpu=$(FPU) -mfloat-abi=$(FLOAT_ABI)

# Include directories for compiler
INCLUDE_DIRS     := \
    -I$(KERNEL_DIR)/include \
    -I$(KERNEL_PORT_DIR) \
    -I$(KERNEL_DIR)/portable/MemMang \
    -I$(DEMO_PROJECT) \
    -Iinclude  # add additional SDK or driver includes here

# Search paths for sources
VPATH            += \
    $(KERNEL_DIR) \
    $(KERNEL_PORT_DIR) \
    $(KERNEL_DIR)/portable/MemMang \
    $(DEMO_PROJECT)

# Compilation flags
CFLAGS           := $(INCLUDE_DIRS) $(THUMB_FLAGS) -c \
                    -Wall -Wextra -Wshadow \
                    -g3 -Os \
                    -ffunction-sections -fdata-sections -fstack-usage

# Linker flags
LDFLAGS          := -T linker.ld \
                    -nostartfiles \
                    -specs=nano.specs -specs=nosys.specs \
                    -Wl,-Map=$(MAP) -Wl,--gc-sections \
                    $(THUMB_FLAGS)

# Source files list
SOURCE_FILES     := \
    $(DEMO_PROJECT)/main.c \
    $(DEMO_PROJECT)/startup.c \
    $(KERNEL_DIR)/list.c \
    $(KERNEL_DIR)/tasks.c \
    $(KERNEL_DIR)/queue.c \
    $(KERNEL_DIR)/event_groups.c \
    $(KERNEL_DIR)/stream_buffer.c \
    $(KERNEL_DIR)/portable/MemMang/heap_4.c \
    $(KERNEL_PORT_DIR)/port.c \
    $(DEMO_PROJECT)/uart.c \
    $(DEMO_PROJECT)/dma.c \
    $(DEMO_PROJECT)/mpu.c 
    

# Object file outputs (filter out any non-.c entries to avoid stray '.')
OBJS := $(filter %.o,$(patsubst %.c,$(OUTPUT_DIR)/%.o,$(notdir $(SOURCE_FILES))))

# QEMU execution settings - check for both signed and unsigned versions
QEMU_BASE_PATH := ../build
QEMU_SIGNED := $(QEMU_BASE_PATH)/qemu-system-arm
QEMU_UNSIGNED := $(QEMU_BASE_PATH)/qemu-system-arm-unsigned

# Use the unsigned version if it exists, otherwise use the signed version
QEMU := $(if $(shell test -f $(QEMU_SIGNED) && echo exists),$(QEMU_SIGNED),$(QEMU_UNSIGNED))
QEMU_FLAGS       := -M s32k3x8 -nographic 
QEMU_EXEC        := $(QEMU) $(QEMU_FLAGS) -kernel $(ELF)

.PHONY: all clean cleanobj qemu_start qemu_debug gdb_start

# Default target: build ELF and binary
all: $(ELF) $(BIN)

# Link ELF from object files
$(ELF): $(OBJS) linker.ld Makefile | $(OUTPUT_DIR)
	@echo "\n--- Final linking ---"
	$(CC) $(LDFLAGS) $(OBJS) -o $@
	$(SIZE) $@

# Generate raw binary from ELF
$(BIN): $(ELF)
	$(OBJCOPY) -O binary $< $@

# Compile source files into objects
$(OUTPUT_DIR)/%.o: %.c Makefile | $(OUTPUT_DIR)
	$(CC) $(CFLAGS) $< -o $@

# Create output directory if missing
$(OUTPUT_DIR):
	mkdir -p $(OUTPUT_DIR)

# Remove object files
cleanobj:
	rm -f $(OUTPUT_DIR)/*.o

# Clean all build artifacts
clean: cleanobj
	rm -f $(ELF) $(BIN) $(MAP)

# Run on QEMU
qemu_start:
	$(QEMU_EXEC)

# Run QEMU in debug mode (gdb server)
qemu_debug:
	$(QEMU_EXEC) -s -S

# Start GDB and connect to remote target
gdb_start:
	$(GDB) $(ELF) -ex "target remote localhost:1234"
