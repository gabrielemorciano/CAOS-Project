#ifndef S32K3_EDMA_H
#define S32K3_EDMA_H

#include "hw/sysbus.h"
#include "qemu/timer.h"
#include "hw/irq.h"
#include "qemu/log.h"
#include "qemu/module.h"
#include <stdint.h>

#define EDMA_NUM_CHANNELS 4    // Define the number of eDMA channels
#define EDMA_BASE_ADDR    0x4020C000    // Define the base address of the eDMA controller
#define TCD_BASE_ADDR     0x40210000    // Define the base address of the TCD memory
#define EDMA_REG_SIZE     0x1800    // Define the size of the register space
#define EDMA_CSR_ERROR        (1 << 2)
#define EDMA_TCD_CSR_INTMAJOR (1 << 1)
#define TYPE_S32K3_EDMA "s32k3-edma"

typedef struct QEMU_PACKED {    // Define the structure for a TCD (Transfer Control Descriptor)
    uint32_t SADDR;        // 0x00  Source address
    uint16_t SOFF;         // 0x04  Source address offset
    uint16_t ATTR;         // 0x06  Transfer attributes
    uint32_t NBYTES;       // 0x08  Number of bytes to transfer per iteration
    uint32_t SLAST;        // 0x0C  Source address adjustment after major loop
    uint32_t DADDR;        // 0x10  Destination address
    uint16_t DOFF;         // 0x14  Destination address offset
    uint16_t CITER;        // 0x16  Current iteration count
    uint32_t DLAST_SGA;    // 0x18  Destination address adjustment or scatter/gather address
    uint16_t CSR;          // 0x1C  Control and status register
    uint16_t BITER;        // 0x1E  Beginning iteration count
} EDMATCD;

struct S32K3EDMAState {
    SysBusDevice parent_obj;    // Inherit from QEMU's system bus device
    MemoryRegion iomem; // Memory region for main control registers
    MemoryRegion tcd_mem;   // Memory region for TCD registers

    EDMATCD tcd[EDMA_NUM_CHANNELS]; // Array of TCDs, one per channel
    uint32_t CH_CSR[EDMA_NUM_CHANNELS]; // Control/Status registers per channel
    uint32_t CH_DONE[EDMA_NUM_CHANNELS];    // Done flags per channel

    uint32_t CSR;   // Global control and status register (not per channel)
    uint32_t ES;    // Error status register
    qemu_irq irq[EDMA_NUM_CHANNELS];
};

OBJECT_DECLARE_SIMPLE_TYPE(S32K3EDMAState, S32K3_EDMA)  // Declare a QEMU object type for the eDMA device

void dma_trigger_request(Object *dma, int channel);

#endif // S32K3_EDMA_H
