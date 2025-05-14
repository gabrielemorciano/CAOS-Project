# Makefile for ARM Cortex-M7
# Author: Tzamn Melendez Carmona, Alessio Carpegna

# FreeRTOS
KERNEL_DIR := ../FreeRTOS
KERNEL_PORT_DIR := $(KERNEL_DIR)/portable/GCC/ARM_CM4F

OUTPUT_DIR := ./Output

DEMO_NAME := demo
ELF := $(OUTPUT_DIR)/$(DEMO_NAME).elf
MAP := $(OUTPUT_DIR)/$(DEMO_NAME).map

# GNU ARM Embedded Toolchain
ARM_GNU := arm-none-eabi-gcc
SIZE := arm-none-eabi-size
# Compiler flags
CPU = cortex-m7

INCLUDE_DIRS = -I$(KERNEL_DIR)/include -I$(KERNEL_PORT_DIR)
INCLUDE_DIRS += -I$(DEMO_PROJECT)

VPATH += $(KERNEL_DIR) $(KERNEL_PORT_DIR) $(KERNEL_DIR)/portable/MemMang
VPATH += $(DEMO_PROJECT)

CFLAGS = $(INCLUDE_DIRS)

# Enable floating point support
CFLAGS += -mfpu=fpv5-d16 -mfloat-abi=hard

CFLAGS += -c

CFLAGS += -mcpu=$(CPU)
# Use the thumb 16 bits instruction set. Required for cortex-M
CFLAGS += -mthumb

# Print all the most common warnings
CFLAGS += -Wall

# Print extra warnings, not included in -Wall
CFLAGS += -Wextra

# Print warnings about variable shadowing (var name = outer scope var name)
CFLAGS += -Wshadow

# Include debug information (-g) with maximum level of detail (3)
CFLAGS += -g3

# Optimize (-O) the size (s) of the generated executable 
CFLAGS += -Os

# Place each function in a dedicated section (see -gc-sections in LDFLAGS)
CFLAGS += -ffunction-sections

# Place each variable in a dedicated section (see -gc-sections in LDFLAGS)
CFLAGS += -fdata-sections

LDFLAGS = -T ./linker.ld
# Don't use the standard start-up files
LDFLAGS += -nostartfiles

# Enable floating point support
LDFLAGS += -mfpu=fpv5-d16 -mfloat-abi=hard

# Optimize compilation to reduce memory
LDFLAGS += -specs=nano.specs

# Optimize compilation targeting a system without any operating system
LDFLAGS += -specs=nosys.specs

CFLAGS += -fstack-usage

# Generate map file with memory layout. Pass option to the linker (-Xlinker)
LDFLAGS += -Wl,-Map=$(MAP)

# Remove unused sections. Used with -ffunction-sections and -fdata-sections
# optimized memory. Pass option to the linker (-Xlinker)
LDFLAGS += -Xlinker --gc-sections

# Link specifically for cortex M3 and thumb instruction set
LDFLAGS += -mcpu=$(CPU) -mthumb

# Files
SOURCE_FILES += ./main.c
SOURCE_FILES += ./startup.c
SOURCE_FILES += $(KERNEL_DIR)/list.c
SOURCE_FILES += $(KERNEL_DIR)/tasks.c
SOURCE_FILES += $(KERNEL_DIR)/portable/MemMang/heap_4.c
SOURCE_FILES += $(KERNEL_PORT_DIR)/port.c
SOURCE_FILES += $(DEMO_PROJECT)/uart.c
SOURCE_FILES += $(DEMO_PROJECT)/dma.c
SOURCE_FILES += $(DEMO_PROJECT)/mpu.c


# QEMU Configuration
QEMU ?= ../build/qemu-system-arm
QEMU_FLAGS = -M s32k3x8 -nographic
qemu_exec = $(QEMU) $(QEMU_FLAGS) -kernel $(ELF)


# Create list of object files with the same names of the sources
OBJS = $(SOURCE_FILES:%.c=%.o)
# Remove path from object filename
OBJS_NOPATH = $(notdir $(OBJS))

# Prepend output dir to object filenames
OBJS_OUTPUT = $(OBJS_NOPATH:%.o=$(OUTPUT_DIR)/%.o)

all: $(ELF)

$(ELF): $(OBJS_OUTPUT) ./linker.ld Makefile
	echo "\n\n--- Final linking ---\n"
	$(ARM_GNU) $(LDFLAGS) $(OBJS_OUTPUT) -o $(ELF)
	$(SIZE) $(ELF)
	

$(OUTPUT_DIR)/%.o : %.c  Makefile $(OUTPUT_DIR)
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

