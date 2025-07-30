# Makefile for ARM Cortex-M7
KERNEL_DIR := ../FreeRTOS
KERNEL_PORT_DIR := $(KERNEL_DIR)/portable/GCC/ARM_CM4F
OUTPUT_DIR := ./Output
DEMO_NAME := demo
ELF := $(OUTPUT_DIR)/$(DEMO_NAME).elf
MAP := $(OUTPUT_DIR)/$(DEMO_NAME).map

# Toolchain
ARM_GNU := arm-none-eabi-gcc
SIZE := arm-none-eabi-size

# Compiler flags
CPU = cortex-m7
INCLUDE_DIRS = -I$(KERNEL_DIR)/include -I$(KERNEL_PORT_DIR) -I$(DEMO_PROJECT)
VPATH += $(KERNEL_DIR) $(KERNEL_PORT_DIR) $(KERNEL_DIR)/portable/MemMang $(DEMO_PROJECT)

CFLAGS = $(INCLUDE_DIRS) -mfpu=fpv5-d16 -mfloat-abi=hard -c -mcpu=$(CPU) -mthumb
CFLAGS += -Wall -Wextra -Wshadow -g3 -Os -ffunction-sections -fdata-sections -fstack-usage

LDFLAGS = -T ./linker.ld -nostartfiles -mfpu=fpv5-d16 -mfloat-abi=hard
LDFLAGS += -specs=nano.specs -specs=nosys.specs -Wl,-Map=$(MAP) -Xlinker --gc-sections -mcpu=$(CPU) -mthumb

# Source files
SOURCE_FILES += ./main.c ./startup.c
SOURCE_FILES += $(KERNEL_DIR)/list.c $(KERNEL_DIR)/tasks.c
SOURCE_FILES += $(KERNEL_DIR)/portable/MemMang/heap_4.c $(KERNEL_PORT_DIR)/port.c
SOURCE_FILES += $(DEMO_PROJECT)/uart.c $(DEMO_PROJECT)/dma.c $(DEMO_PROJECT)/mpu.c

# QEMU
QEMU ?= ../build/qemu-system-arm
QEMU_FLAGS = -M s32k3x8 -nographic
qemu_exec = $(QEMU) $(QEMU_FLAGS) -kernel $(ELF)

# Object files
OBJS = $(SOURCE_FILES:%.c=%.o)
OBJS_NOPATH = $(notdir $(OBJS))
OBJS_OUTPUT = $(OBJS_NOPATH:%.o=$(OUTPUT_DIR)/%.o)

all: $(ELF)

$(ELF): $(OBJS_OUTPUT) ./linker.ld Makefile
	@echo "\n\n--- Final linking ---\n"
	$(ARM_GNU) $(LDFLAGS) $(OBJS_OUTPUT) -o $(ELF)
	$(SIZE) $(ELF)

$(OUTPUT_DIR)/%.o : %.c Makefile $(OUTPUT_DIR)
	$(ARM_GNU) $(CFLAGS) -c $< -o $@

$(OUTPUT_DIR):
	mkdir -p $(OUTPUT_DIR)

cleanobj:
	rm -f $(OUTPUT_DIR)/*.o

clean:
	rm -rf $(ELF) $(MAP) $(OUTPUT_DIR)/*.o $(OUTPUT_DIR)

qemu_start:
	$(qemu_exec)

qemu_debug:
	$(qemu_exec) -s -S

gdb_start:
	arm-none-eabi-gdb $(ELF)