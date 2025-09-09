# S32K3X8EVB Emulation in QEMU with FreeRTOS

This project emulates the **NXP S32K3X8EVB** board within **QEMU**.
In addition to the board's main components, such as the CPU and memory, several peripherals have been implemented, including:
- **UART** (Universal Asynchronous Receiver-Transmitter)
- **DMA** (Direct Memory Access)
A **Memory Protection Unit (MPU)** has also been implemented, responsible for memory protection.

## Repository Structure

```
.
├── FIRMWARE/
| ├── Output/                 # Output repository
│ ├── dma.c                 # DMA driver - source code
│ ├── dma.h                 # DMA driver - header
│ ├── linker.ld             # Linker script
│ ├── main.c                # Demo application
│ ├── Makefile              # Makefile with build instructions
│ ├── mpu.c                 # MPU driver - source code
│ ├── mpu.h                 # MPU driver - header
│ ├── startup.c             # Cortex-M7 startup code
│ ├── uart.c                # UART driver - source code
│ └── uart.h                # UART driver - header
├── FreeRTOS/               # FreeRTOS files
└── qemu                    # QEMU directory with custom model
```

## Getting Started

### Prerequisites

Before building and running the project, make sure the following tools and dependencies are installed on your system:

- **Linux-based operating system** (e.g., Ubuntu, Debian, Fedora)  
- **Git** – for cloning the repository and managing submodules  
- **QEMU** – used to emulate the target hardware platform  
- **FreeRTOS** – real-time operating system (included as a submodule)  
- **ARM GCC Toolchain** (`gcc-arm-none-eabi`) – cross-compiler for Cortex-M processors  
- **Make** – for building the application and managing the build process  
- **Ninja build system** – required to build QEMU efficiently  

### Clone the repository

To get started, clone the repository (including the required submodules) using the following command:

```bash
git clone --recurse-submodules <repository-url>
````

Then move into the project directory:

```bash
cd <repository-name>
```

## Build and run the project

### 1. Build QEMU with the board model

To build QEMU with support for the S32K3X8EVB board, run the following commands inside the group37/qemu/ directory:

```bash
cd ./qemu
./configure --target-list=arm-softmmu
make -j
```

- `./configure --target-list=arm-softmm`: configures QEMU, enabling the ARM system emulator target (arm-softmmu).
- `make -j`: builds QEMU in parallel, using multiple CPU cores.

After this step, the qemu-system-arm executable will be available inside the qemu/build/ directory.

### 2. Check if the board is seen by QEMU
To check if QEMU correctly recognizes the S32K3X8EVB board, run:

```bash
./qemu-system-arm -M help | grep s32k3x8evb
```
This command lists all supported boards and filters the output for *s32k3x8evb*.

If everything was built correctly, the command should output a line such as:
```bash
s32k3x8evb           NXP S32K348 EVB Board
```

If nothing is shown, the board was not included correctly in the QEMU build.

### 3. Build and run the application 
To compile and run the **demo application**, move into the `group37/app/` directory and execute:

```bas
make clean
make
make qemu_start
```

- `make clean`: removes previously compiled files.
- `make`: compiles the application, generating an ELF executable (e.g., Output/prova.elf).
- `make qemu_start`: launches QEMU and loads the application on the emulated board.

The terminal should display the output of the demo application.

### 4. Debug the project

To debug the application using *GDB multiarch*, follow these steps:

1. In the first terminal, inside the `group37/` directory, run:

```bash
gdb-multiarch ./Output/prova.elf 
```

This starts GDB and loads the compiled ELF fie.

2. In a second terminal, move into the `group37/app/` directory and run:

```bash
make qemu_debug
```

3. Back in the first terminal (GDB), connect to the QEMU debug server:

```bash
target remote localhost:1234
```
Using these commands, GDB will connect to the QEMU instance, allowing you to use standard debugging commands such as break, step, continue, and inspect memory or CPU registers.

### Notes
- Step 2 (checking QEMU for the board) only needs to be performed the first time after building QEMU.
- The `make qemu_start` and `make qemu_debug` targets are defined in the application’s Makefile to simplify execution and debugging.
`

## License
This work is licensed under a <a rel="license" href="https://creativecommons.org/licenses/by-nc/4.0/">Attribution-NonCommercial 4.0 International</a>.

## Authors
Debora Bini, Benedetta Fasiello, Giulia Foy, Marco Pio Sciota, Lorenza Vescovi

## Acknowledgment
For more detailed documentation, please refer to the document within the repository.