#ifndef S32K3_EDMA_H
#define S32K3_EDMA_H

#include "hw/sysbus.h"
#include "qemu/timer.h"
#include "hw/irq.h"
#include "qemu/log.h"
#include "qemu/module.h"
#include <stdint.h>
#include "exec/memory.h" 

// Define the number of eDMA channels
#define EDMA_NUM_CHANNELS 4
// Define the base address of the eDMA controller
#define EDMA_BASE_ADDR    0x4020C000    
// Define the base address of the TCD memory
#define TCD_BASE_ADDR     0x40210000    
// Define the size of the register space
#define EDMA_REG_SIZE     0x1800    
// Set when an error occurs during a DMA transfer
#define EDMA_CSR_ERROR        (1 << 2)
// When set, the DMA controller will raise an interrupt when the major loop finishes
#define EDMA_TCD_CSR_INTMAJOR (1 << 1)
// QEMU type name for the eDMA device
#define TYPE_S32K3_EDMA "s32k3-edma"

// Define the structure for a TCD (Transfer Control Descriptor)
typedef struct QEMU_PACKED {
    // 0x00  Source address    
    uint32_t SADDR;        
    // 0x04  Source address offset
    uint16_t SOFF;        
    // 0x06  Transfer attributes 
    uint16_t ATTR;         
    // 0x08  Number of bytes to transfer per iteration
    uint32_t NBYTES;       
    // 0x0C  Source address adjustment after major loop
    uint32_t SLAST;        
    // 0x10  Destination address
    uint32_t DADDR;        
    // 0x14  Destination address offset
    uint16_t DOFF;         
    // 0x16  Current iteration count
    uint16_t CITER;        
    // 0x18  Destination address adjustment or scatter/gather address
    uint32_t DLAST_SGA;    
    // 0x1C  Control and status register
    uint16_t CSR;          
    // 0x1E  Beginning iteration count
    uint16_t BITER;        
} EDMATCD;

struct S32K3EDMAState {
    // Inherit from QEMU's system bus device
    SysBusDevice parent_obj;    
    // Memory region for main control registers
    MemoryRegion iomem; 
    // Memory region for TCD registers
    MemoryRegion tcd_mem;   

    // Array of TCDs, one per channel
    EDMATCD tcd[EDMA_NUM_CHANNELS]; 
    // Control/Status registers per channel
    uint32_t CH_CSR[EDMA_NUM_CHANNELS]; 
    // Done flags per channel
    uint32_t CH_DONE[EDMA_NUM_CHANNELS];    

    // Global control and status register (not per channel)
    uint32_t CSR;   
    // Error status register
    uint32_t ES;    
    // Array of IRQ lines, one per DMA channel
    qemu_irq irq[EDMA_NUM_CHANNELS];
};

// Declare a QEMU object type for the eDMA device
OBJECT_DECLARE_SIMPLE_TYPE(S32K3EDMAState, S32K3_EDMA)  

void dma_trigger_request(Object *dma, int channel);

#endif // S32K3_EDMA_H
