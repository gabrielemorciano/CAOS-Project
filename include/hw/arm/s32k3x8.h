#ifndef S32K3X8EVB_H
#define S32K3X8EVB_H

#include "qemu/osdep.h"      
#include "qemu/units.h"            
#include "qemu/cutils.h"           
#include "qapi/error.h"    
#include "qemu/error-report.h"   
#include "hw/arm/boot.h"       
#include "hw/arm/armv7m.h"        
#include "hw/boards.h"          
#include "exec/address-spaces.h"    
#include "hw/qdev-properties.h"     
#include "hw/qdev-clock.h"
#include "qom/object.h"          
#include "hw/arm/s32k3x8_mpu.h"     
#include "hw/char/s32k3x8_lpuart.h"     
#include "hw/dma/s32k3x8_dma.h"     

// QEMU machine type name
#define TYPE_S32K3X8_MACHINE MACHINE_TYPE_NAME("s32k3x8")  

// Declare a new object type and associate it with the MachineClass
OBJECT_DECLARE_TYPE(S32K3X8MachineState, MachineClass, S32K3X8_MACHINE)   

// Size of each SRAM region (256 KB)
#define SRAM_SIZE  0x40000 

// Base addresses for the SRAM regions 
#define SRAM0_BASE 0x20400000
#define SRAM1_BASE 0x20440000
#define SRAM2_BASE 0x20480000

// Default RAM size 
#define DEFAULT_RAM_SIZE    (1152 * KiB) 

// Main SYSCLK frequency in Hz
#define SYSCLK_FRQ 24000000             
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