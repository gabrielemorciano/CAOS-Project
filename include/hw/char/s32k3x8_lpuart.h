#ifndef HW_ARM_S32K3X8_LPUART_H
#define HW_ARM_S32K3X8_LPUART_H

#include "qemu/osdep.h"
#include "hw/sysbus.h"
#include "qom/object.h"

// UART base address (used to map UART registers in memory)
#define S32K3X8_LPUART0_BASE    0x40328000  

// UART register offsets (used for MMIO access)
#define S32K3X8_LPUART_BAUD     0x10
#define S32K3X8_LPUART_CTRL     0x18
#define S32K3X8_LPUART_DATA     0x1C
#define S32K3X8_LPUART_STAT     0x14

// UART status and control flags
#define LPUART_STATUS_TX_COMPLETE (1 << 0) // Bit 0: Set when transmission is complete
#define LPUART_CTRL_INTERRUPT_ENABLE (1 << 1) // Bit 1: Enable TX interrupt generation


// Structure representing the UART's internal state
typedef struct S32K3X8LpuartState {
    SysBusDevice parent_obj;    // Inherit from SysBusDevice for QEMU's device system
    MemoryRegion mem;   // Memory region for MMIO (register-mapped access)
    uint32_t baud_rate; // Stores the configured baud rate
    uint32_t control;   // Stores control register state (interrupt flags, etc.)
    uint32_t status;    // Stores status flags (e.g., TX complete)
    uint32_t data;  // Holds the last value written to or read from the DATA register
    FILE *output;   // Output stream (e.g., stdout or redirected to a log file)
    qemu_irq irq; // IRQ line used to signal interrupts to the CPU
    bool interrupt_enabled; // Internal flag to track whether TX interrupts are enabled
} S32K3X8LpuartState;

// Object type definitions (QEMU-specific)
#define TYPE_S32K3X8_LPUART "s32k3x8_lpuart"
OBJECT_DECLARE_TYPE(S32K3X8LpuartState, s32k3x8_lpuart, S32K3X8_LPUART)

// Function declarations for UART behavior
uint64_t lpuart_read(void *opaque, hwaddr addr, unsigned size);    // Read from UART register
void lpuart_write(void *opaque, hwaddr addr, uint64_t val, unsigned size); // Write to UART register
void lpuart_class_init(ObjectClass *klass, void *data);    // Class initialization for QEMU object model
void lpuart_realize(DeviceState *dev, Error **errp);   // Final device setup before use
void uart_send_dma(uint8_t *data, uint16_t length); // Sends data via UART using DMA 
void uart_receive_dma(uint8_t *buffer, uint16_t length);    // Receives data via UART using DMA

#endif 