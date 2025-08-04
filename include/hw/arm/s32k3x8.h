#ifndef S32K3X8EVB_H
#define S32K3X8EVB_H

#include "qemu/osdep.h"            // Platform-specific dependencies, such as memory management or system interfaces
#include "qemu/units.h"             // Library to use KiB for unit conversions
#include "qemu/cutils.h"            // Library to use size_to_str (convert sizes to human-readable strings)
#include "qapi/error.h"             // Library to use error_fatal (handling critical errors in QEMU)
#include "qemu/error-report.h"      // Provides error reporting utilities in QEMU for structured error management
#include "hw/arm/boot.h"            // ARM-specific boot-related functions and definitions for ARM systems
#include "hw/arm/armv7m.h"          // Library to use TYPE_ARMV7M (ARMv7-M architecture specific types and functions for microcontrollers)
#include "hw/boards.h"              // Library to use TYPE_MACHINE (machine types and configurations, board definitions)
#include "exec/address-spaces.h"    // Library to handle address spaces, managing memory access and mappings in QEMU
#include "hw/qdev-properties.h"     // Library to include qdev-core.h for DeviceState (handling device properties in QEMU's device model)
#include "hw/qdev-clock.h"          // Deals with clock management for QEMU devices, handling time and synchronization
#include "qom/object.h"             // Library to use TypeInfo (object system in QEMU, allowing type introspection and manipulation)
#include "hw/arm/s32k3x8_mpu.h"  /* MPU device header */


#define TYPE_S32K3X8_MACHINE MACHINE_TYPE_NAME("s32k3x8")  // QEMU machine type name
OBJECT_DECLARE_TYPE(S32K3X8MachineState, MachineClass, S32K3X8_MACHINE)   // Declare a new object type and associate it with the MachineClass

/* MPU base address in system control space (same as CPU register map) */
#define S32K3X8_MPU_BASE  0xE000ED90

#define SYSCLK_FRQ 24000000             // Main SYSCLK frequency in Hz
#define FLASH_BASE_ADDRESS 0x00000000
#define FLASH_SIZE (2 * 1024 * 1024)    // 2MB

struct S32K3X8MachineState {
    MachineState parent;
    ARMv7MState armv7m;     // State for a generic ARM processor, later associated with Cortex-M7 (ARMv7-M)
    MemoryRegion sram0;     // Memory region for SRAM
    MemoryRegion sram1;
    MemoryRegion sram2;
    MemoryRegion flash;
    Clock *sysclk;
    SysBusDevice *uart;  // UART device
    SysBusDevice *dma; // DMA controller
    SysBusDevice *mpu;  // MPU controller
    qemu_irq irq;        // IRQ line
};

#endif // S32K3X8EVB_H