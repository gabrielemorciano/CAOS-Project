#include "qemu/osdep.h"
#include "hw/dma/s32k3x8_dma.h"

static void edma_transfer(S32K3EDMAState *s, int ch)
{
    EDMATCD *tcd = &s->tcd[ch];
    uint32_t src = tcd->SADDR;
    uint32_t dst = tcd->DADDR;

    for (int i = 0; i < tcd->BITER; i++) {
        for (int j = 0; j < tcd->NBYTES; j += 4) {
            uint32_t data = 0;
            cpu_physical_memory_read(src + j, &data, 4);
            cpu_physical_memory_write(dst + j, &data, 4);
        }
        src += tcd->SLAST;
        dst += tcd->DOFF;
    }

    s->CH_DONE[ch] = 1;
    s->CH_CSR[ch] &= ~0x1;          // Clear START
    s->CH_CSR[ch] |= (1 << 1);      // Set INTMAJOR
}

static uint64_t edma_ctrl_read(void *opaque, hwaddr addr, unsigned size)
{
    S32K3EDMAState *s = opaque;
    if (addr >= 0x100 && addr < 0x180) {
        int ch = (addr - 0x100) / 4;
        return s->CH_CSR[ch];
    }
    return 0;
}

static void edma_ctrl_write(void *opaque, hwaddr addr, uint64_t val, unsigned size)
{
    S32K3EDMAState *s = opaque;
    if (addr >= 0x100 && addr < 0x180) {
        int ch = (addr - 0x100) / 4;
        s->CH_CSR[ch] = val;
        if (val & 0x1) { // START bit
            edma_transfer(s, ch);
        }
    }
}

static uint64_t edma_tcd_read(void *opaque, hwaddr addr, unsigned size)
{
    S32K3EDMAState *s = opaque;
    int ch = addr / 0x40;
    int offset = addr % 0x40;
    EDMATCD *tcd = &s->tcd[ch];

    switch (offset) {
        case 0x00: return tcd->SADDR;
        case 0x04: return tcd->SOFF;
        case 0x06: return tcd->ATTR;
        case 0x08: return tcd->NBYTES;
        case 0x0C: return tcd->SLAST;
        case 0x10: return tcd->DADDR;
        case 0x14: return tcd->DOFF;
        case 0x16: return tcd->CITER;
        case 0x18: return tcd->DLAST_SGA;
        case 0x1C: return tcd->CSR;
        case 0x1E: return tcd->BITER;
        default: return 0;
    }
}

static void edma_tcd_write(void *opaque, hwaddr addr, uint64_t val, unsigned size)
{
    S32K3EDMAState *s = opaque;
    int ch = addr / 0x40;
    int offset = addr % 0x40;
    EDMATCD *tcd = &s->tcd[ch];

    switch (offset) {
        case 0x00: tcd->SADDR = val; break;
        case 0x04: tcd->SOFF = val; break;
        case 0x06: tcd->ATTR = val; break;
        case 0x08: tcd->NBYTES = val; break;
        case 0x0C: tcd->SLAST = val; break;
        case 0x10: tcd->DADDR = val; break;
        case 0x14: tcd->DOFF = val; break;
        case 0x16: tcd->CITER = val; break;
        case 0x18: tcd->DLAST_SGA = val; break;
        case 0x1C: tcd->CSR = val; break;
        case 0x1E: tcd->BITER = val; break;
        default: break;
    }
}

static const MemoryRegionOps edma_ctrl_ops = {
    .read = edma_ctrl_read,
    .write = edma_ctrl_write,
    .endianness = DEVICE_NATIVE_ENDIAN,
};

static const MemoryRegionOps edma_tcd_ops = {
    .read = edma_tcd_read,
    .write = edma_tcd_write,
    .endianness = DEVICE_NATIVE_ENDIAN,
};

static void edma_init(Object *obj)
{
    S32K3EDMAState *s = S32K3_EDMA(obj);

    memory_region_init_io(&s->iomem, obj, &edma_ctrl_ops, s, "s32k3-edma", EDMA_REG_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(obj), &s->iomem);

    memory_region_init_io(&s->tcd_mem, obj, &edma_tcd_ops, s, "s32k3-edma-tcd", 0x1000);
    sysbus_init_mmio(SYS_BUS_DEVICE(obj), &s->tcd_mem);
}

static void edma_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    dc->desc = "S32K3x8 eDMA";
}

static const TypeInfo edma_info = {
    .name          = TYPE_S32K3_EDMA,
    .parent        = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(S32K3EDMAState),
    .instance_init = edma_init,
    .class_init    = edma_class_init,
};

static void edma_register_types(void)
{
    type_register_static(&edma_info);
}

type_init(edma_register_types)
