#ifndef HW_ARM_S32K3X8_LPUART_H
#define HW_ARM_S32K3X8_LPUART_H

#include "hw/sysbus.h"
#include "chardev/char.h"
#include "qemu/units.h"
#include "hw/qdev-properties.h"
#include "qemu/main-loop.h"
#include "qom/object.h"
#include "hw/irq.h"
#include "hw/qdev-core.h"


// UART base address (used to map UART registers in memory) 
#define S32K3X8_LPUART0_BASE 0x40328000

// UART register offsets (used for MMIO access) 
#define S32K3X8_LPUART_BAUD 0x10
#define S32K3X8_LPUART_STAT 0x14
#define S32K3X8_LPUART_CTRL 0x18
#define S32K3X8_LPUART_DATA 0x1C
#define S32K3X8_LPUART_SIMRX 0x20


// DMA Channel definitions
#define DMA_CHANNEL_UART_TX   1
#define DMA_CHANNEL_UART_RX   2

// UART status register flags (STAT) 

// Transmit Data Register Empty
#define LPUART_STATUS_TDRE (1 << 23) 
// Transmission Complete 
#define LPUART_STATUS_TC (1 << 22) 
// Receive Data Register Full 
#define LPUART_STATUS_RDRF (1 << 21) 
// Idle Line Flag 
#define LPUART_STATUS_IDLE (1 << 20) 
// Receiver Overrun Flag
#define LPUART_STATUS_OR (1 << 19) 
// Noise Flag
#define LPUART_STATUS_NF (1 << 18) 
// Framing Error Flag
#define LPUART_STATUS_FE (1 << 17) 
// Parity Error Flag
#define LPUART_STATUS_PF (1 << 16) 

// UART Control Register bits

// Receiver Enable
#define LPUART_CTRL_RE        (1 << 18)  
// Transmitter Enable
#define LPUART_CTRL_TE        (1 << 19)  
// Receiver Interrupt Enable
#define LPUART_CTRL_RIE       (1 << 21)  
// Transmitter Interrupt Enable
#define LPUART_CTRL_TIE       (1 << 23)  
// Transmission Complete Interrupt Enable
#define LPUART_CTRL_TCIE      (1 << 22)  
// Idle Line Interrupt Enable
#define LPUART_CTRL_ILIE      (1 << 20)  
// DMA Enable for TX
#define LPUART_CTRL_DMA_EN    (1 << 24)  
// DMA Enable for RX
#define LPUART_CTRL_DMA_RX_EN (1 << 25) 
// Loopback
#define LPUART_CTRL_LOOPBACK  (1 << 26)


// Structure representing the UART's internal state 
typedef struct S32K3X8LpuartState {
    // Inherit from SysBusDevice for QEMU's device system 
    SysBusDevice parent_obj; 
    // Memory region for MMIO (register-mapped access)
    MemoryRegion mem; 
    
    // UART register values

    // BAUD register - baud rate configuration 
    uint32_t baud_rate; 
    // CTRL register - control flags and interrupt enables
    uint32_t control; 
    // STAT register - status flags
    uint32_t status; 
    // Last transmitted data
    uint32_t tx_data; 
    // Last received data
    uint32_t rx_data; 
    
    // Device configuration

    // Output stream
    FILE *output; 
    // IRQ line used to signal interrupts to the CPU
    qemu_irq irq; 

    // DMA connection
    Object *dma;
    // bottom half for triggering DMA during the main task
    QEMUBH *dma_bh; 
} S32K3X8LpuartState;

// Object type definitions (QEMU-specific)
#define TYPE_S32K3X8_LPUART "s32k3x8_lpuart"
#define TYPE_S32K3_EDMA "s32k3-edma"

OBJECT_DECLARE_TYPE(S32K3X8LpuartState, s32k3x8_lpuart, S32K3X8_LPUART)

void lpuart_simulate_rx_data(S32K3X8LpuartState *s, uint8_t data);

#endif
