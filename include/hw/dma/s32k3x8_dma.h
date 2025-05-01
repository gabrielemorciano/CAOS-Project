#ifndef S32K3_EDMA_H
#define S32K3_EDMA_H

#include "hw/sysbus.h"
#include "qemu/timer.h"
#include "qemu/log.h"
#include "qemu/module.h"
#include <stdint.h>

#define EDMA_NUM_CHANNELS 32
#define EDMA_BASE_ADDR    0x4020C000
#define TCD_BASE_ADDR     0x40210000
#define EDMA_REG_SIZE     0x1800
#define TYPE_S32K3_EDMA "s32k3-edma"

typedef struct QEMU_PACKED {
    uint32_t SADDR;        // 0x00
    uint16_t SOFF;         // 0x04
    uint16_t ATTR;         // 0x06
    uint32_t NBYTES;       // 0x08
    uint32_t SLAST;        // 0x0C
    uint32_t DADDR;        // 0x10
    uint16_t DOFF;         // 0x14
    uint16_t CITER;        // 0x16
    uint32_t DLAST_SGA;    // 0x18
    uint16_t CSR;          // 0x1C
    uint16_t BITER;        // 0x1E
} EDMATCD;

struct S32K3EDMAState {
    SysBusDevice parent_obj;
    MemoryRegion iomem;
    MemoryRegion tcd_mem;

    EDMATCD tcd[EDMA_NUM_CHANNELS];
    uint32_t CH_CSR[EDMA_NUM_CHANNELS];
    uint32_t CH_DONE[EDMA_NUM_CHANNELS];

    uint32_t CSR;
    uint32_t ES;
};

OBJECT_DECLARE_SIMPLE_TYPE(S32K3EDMAState, S32K3_EDMA)

#endif // S32K3_EDMA_H
