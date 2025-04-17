#include "qemu/osdep.h"
#include "hw/dma/s32k3x8_dma.h"


static void edma_transfer(S32K3EDMAState *s, int ch)
{
    EDMATCD *tcd = &s->tcd[ch];

    for (int i = 0; i < tcd->CITER; i++) {
        for (int j = 0; j < tcd->NBYTES; j += 4) {
            uint32_t data;
            cpu_physical_memory_read(tcd->SADDR + j, &data, 4);
            cpu_physical_memory_write(tcd->DADDR + j, &data, 4);
        }
    }

    s->CH_DONE[ch] = 1;
    s->CH_CSR[ch] &= ~0x1; // Clear START bit
}

static uint64_t edma_read(void *opaque, hwaddr addr, unsigned size) {
    S32K3EDMAState *s = opaque;

    // Read from CHn_CSR region (0x100 - 0x180)
    if (addr >= 0x100 && addr < 0x180) {
        int ch = (addr - 0x100) / 4;
        return s->CH_CSR[ch];
    }

    // Read from TCD region (0x4021_0000 - 0x4021_8000)
    if (addr >= TCD_BASE_ADDR && addr < (TCD_BASE_ADDR + 0x800)) {
        int ch = (addr - TCD_BASE_ADDR) / 0x20;
        int offset = (addr - TCD_BASE_ADDR) % 0x20;
        EDMATCD *tcd = &s->tcd[ch];

        switch (offset) {
            case 0x00: return tcd->SADDR;
            case 0x04: return tcd->DADDR;
            case 0x08: return tcd->NBYTES;
            case 0x0C: return tcd->CITER;
            case 0x10: return tcd->BITER;
            case 0x14: return tcd->CSR;
            default: return 0;
        }
    }

    return 0;
}

static void edma_write(void *opaque, hwaddr addr, uint64_t val, unsigned size) {
    S32K3EDMAState *s = opaque;

    // Handle CHn_CSR (0x100 - 0x180)
    if (addr >= 0x100 && addr < 0x180) {
        int ch = (addr - 0x100) / 4;
        s->CH_CSR[ch] = val;

        if (val & 0x1) { // If START bit is set
            edma_transfer(s, ch);
        }
        return;
    }

    // Handle TCD registers (0x4021_0000 - 0x4021_8000)
    if (addr >= TCD_BASE_ADDR && addr < (TCD_BASE_ADDR + 0x800)) {
        int ch = (addr - TCD_BASE_ADDR) / 0x20;
        int offset = (addr - TCD_BASE_ADDR) % 0x20;
        EDMATCD *tcd = &s->tcd[ch];

        switch (offset) {
            case 0x00: tcd->SADDR = val; break;
            case 0x04: tcd->DADDR = val; break;
            case 0x08: tcd->NBYTES = val; break;
            case 0x0C: tcd->CITER = val; break;
            case 0x10: tcd->BITER = val; break;
            case 0x14: tcd->CSR = val; break;
            default: break;
        }
        return;
    }
}

static const MemoryRegionOps edma_ops = {
    .read = edma_read,
    .write = edma_write,
    .endianness = DEVICE_NATIVE_ENDIAN,
};

static void edma_init(Object *obj)
{
    S32K3EDMAState *s = S32K3_EDMA(obj);

    memory_region_init_io(&s->iomem, obj, &edma_ops, s, "s32k3-edma", EDMA_REG_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(obj), &s->iomem);

    // Initialize TCD memory region (starting at 0x4021_0000)
    memory_region_init_io(&s->tcd_mem, obj, &edma_ops, s, "s32k3-edma-tcd", 0x1000);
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