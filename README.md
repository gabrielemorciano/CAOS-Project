# S32K3X8EVB Emulation in QEMU with FreeRTOS

This project provides a complete emulation environment for the **NXP S32K3X8EVB** development board using **QEMU**. The implementation includes both the core board components (CPU and memory) and essential peripherals to enable comprehensive firmware development and testing.

## Features

### Implemented Peripherals
- **UART** (Universal Asynchronous Receiver-Transmitter) - Serial communication interface
- **DMA** (Direct Memory Access) - High-performance data transfer controller
- **MPU** (Memory Protection Unit) - Advanced memory protection and access control

## Project Architecture

The repository is organized as follows:

```
.
├── FIRMWARE/                   # Firmware development environment
│   ├── Output/                 # Build artifacts and binaries
│   ├── dma.c                   # DMA peripheral driver implementation
│   ├── dma.h                   # DMA driver interface definitions
│   ├── linker.ld               # Memory layout and linking configuration
│   ├── main.c                  # Demonstration application
│   ├── Makefile                # Build automation and toolchain configuration
│   ├── mpu.c                   # Memory Protection Unit driver implementation
│   ├── mpu.h                   # MPU driver interface definitions
│   ├── startup.c               # Cortex-M7 processor initialization code
│   ├── uart.c                  # UART peripheral driver implementation
│   └── uart.h                  # UART driver interface definitions
├── FreeRTOS/                   # Real-time operating system (submodule)
└── qemu/                       # Custom QEMU implementation with S32K3X8EVB model
```

## Prerequisites

Ensure the following tools and dependencies are installed on your development system:

| Tool | Purpose | Package Name |
|------|---------|--------------|
| **Git** | Version control and submodule management | `git` |
| **QEMU** | Hardware emulation platform | `qemu-system-arm` |
| **ARM GCC Toolchain** | Cross-compilation for Cortex-M processors | `gcc-arm-none-eabi` |
| **Make** | Build system automation | `make` |
| **Ninja** | High-performance build system (QEMU dependency) | `ninja-build` |

> **Note**: FreeRTOS is included as a Git submodule and will be automatically downloaded during the clone process.

## Quick Start Guide

### Step 1: Repository Setup

Clone the repository with all required submodules:

```bash
git clone --recurse-submodules <repository-url>
cd <repository-name>
```

### Step 2: Build QEMU with S32K3X8EVB Support

Navigate to the project root directory and configure QEMU:

```bash
./configure --target-list=arm-softmmu
make -j$(nproc)
```

**Command Explanation:**
- `./configure --target-list=arm-softmmu` - Configures QEMU to build only the ARM system emulator
- `make -j$(nproc)` - Compiles QEMU using all available CPU cores for faster build times

Upon successful completion, the `qemu-system-arm` executable will be available in the `qemu/build/` directory.

### Step 3: Verify Board Integration

Confirm that QEMU recognizes the S32K3X8EVB board model:

```bash
./build/qemu-system-arm -M help | grep s32k3x8
```

**Expected Output:**
```
s32k3x8           ARM S32K3X8 Cortex-M7
```

If no output is displayed, the board model was not successfully integrated into the QEMU build.

### Step 4: Build and Execute the Demo Application

Navigate to the firmware directory and build the demonstration application:

```bash
cd FIRMWARE/
make clean && make && make qemu_start
```

**Build Process:**
1. `make clean` - Removes previous build artifacts
2. `make` - Compiles the application and generates the ELF binary (`Output/demo.elf`)
3. `make qemu_start` - Launches QEMU with the compiled application

The demo application output will be displayed in the terminal console.

## Development and Debugging

### GDB Debugging Setup

For advanced debugging capabilities using GDB, follow this two-terminal workflow:

#### Terminal 1: Start QEMU Debug Server
```bash
cd FIRMWARE/
make && make qemu_debug
```

This command:
- Compiles the application if needed
- Launches QEMU with GDB server enabled (port 1234)
- Halts CPU execution at startup, waiting for debugger connection

#### Terminal 2: Connect GDB Debugger
```bash
cd FIRMWARE/
make gdb_start
```

This automatically connects to the QEMU GDB server and provides access to standard debugging commands:
- `break <function/address>` - Set breakpoints
- `step` / `next` - Single-step execution
- `continue` - Resume execution
- `info registers` - Inspect CPU registers
- `x/<format> <address>` - Examine memory contents

## Platform-Specific Notes

### macOS Compatibility

On macOS systems, QEMU binaries are not code-signed by default. The Makefile automatically handles this by checking for both signed and unsigned binary variants:

```makefile
QEMU_SIGNED   := ../build/qemu-system-arm
QEMU_UNSIGNED := ../build/qemu-system-arm-unsigned
```

The build system will automatically select the appropriate binary based on availability.

## License

This project is licensed under the [Creative Commons Attribution-NonCommercial 4.0 International License](https://creativecommons.org/licenses/by-nc/4.0/).

## Contributors

- **Chiappa Christian** - Project Developer
- **Giacconi Alessandro** - Project Developer  
- **Morciano Gabriele** - Project Developer

## Additional Resources

For comprehensive technical documentation, implementation details, and advanced usage scenarios, please refer to the detailed documentation files included within this repository.