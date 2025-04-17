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

typedef struct {
    uint32_t SADDR;
    uint16_t SOFF;
    uint16_t ATTR;
    uint32_t NBYTES;
    uint32_t SLAST;
    uint32_t DADDR;
    uint16_t DOFF;
    uint16_t CITER;
    uint32_t DLAST_SGA;
    uint16_t CSR;
    uint16_t BITER;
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