#include "qemu/osdep.h"
#include "hw/dma/s32k3x8_dma.h"

static void edma_update_irq(S32K3EDMAState *s, int ch)
{
    bool irq_pend = false;

    /* Interrupt on major-loop-complete? */
    if (s->CH_DONE[ch] && (s->tcd[ch].CSR & EDMA_TCD_CSR_INTMAJOR)) {
        irq_pend = true;
    }
    
    /* Error conditions */
    if (s->CH_CSR[ch] & EDMA_CSR_ERROR) {
        irq_pend = true;
    }
    
    qemu_set_irq(s->irq[ch], irq_pend);
}

static void edma_transfer(S32K3EDMAState *s, int ch)
{
    EDMATCD *tcd = &s->tcd[ch]; // Get the Transfer Control Descriptor (TCD) for the channel

    uint32_t src = tcd->SADDR;  // Source address
    uint32_t dst = tcd->DADDR;  // Destination address

    uint16_t citer = tcd->CITER;    // Current iteration count
    uint16_t nbytes = tcd->NBYTES;  // Number of bytes per transfer
    int16_t soff = tcd->SOFF;   // Source address offset per transfer
    int16_t doff = tcd->DOFF;   // Destination address offset per transfer
    int32_t slast = tcd->SLAST; // Address adjustment after major loop
    int32_t dlast_sga = tcd->DLAST_SGA; // Destination address adjustment after major loop

    for (int i = 0; i < citer; i++) {
        uint32_t data = 0;  // Temporary variable to hold the data being transferred

        cpu_physical_memory_read(src, &data, nbytes);   // Read data from the source address
        cpu_physical_memory_write(dst, &data, nbytes);  // Write data to the destination address

        src += soff;    // Update source address for the next iteration
        dst += doff;    // Update destination address for the next iteration
    }

    src += slast;   // Apply source address correction after the loop
    dst += dlast_sga;   // Apply destination address correction after the loop

    tcd->SADDR = src;   // Save updated source address
    tcd->DADDR = dst;   // Save updated destination address

    s->CH_DONE[ch] = 1; // Mark the channel as done
    s->CH_CSR[ch] &= ~0x1;         // Clear the START bit
    edma_update_irq(s, ch);
}


static uint64_t edma_ctrl_read(void *opaque, hwaddr addr, unsigned size)
{
    S32K3EDMAState *s = opaque;
    if (addr >= 0x100 && addr < 0x180) {    // Check if the address is in the valid CSR range
        int ch = (addr - 0x100) / 4;    // Calculate the channel index based on address offset
        return s->CH_CSR[ch];   // Return the channel's control/status register value
    }
    return 0;
}

static void edma_ctrl_write(void *opaque, hwaddr addr, uint64_t val, unsigned size)
{
    S32K3EDMAState *s = opaque;
    if (addr >= 0x100 && addr < 0x180) {
        int ch = (addr - 0x100) / 4;
        s->CH_CSR[ch] = val;    // Write the value to the control/status register
        if (val & 0x1) { // If START bit is set
            edma_transfer(s, ch);   // Trigger DMA transfer on this channel
        }
    }
}

static uint64_t edma_tcd_read(void *opaque, hwaddr addr, unsigned size)
{
    S32K3EDMAState *s = opaque;
    int ch = addr / 0x40;   // Each channel has 0x40 bytes of TCD space
    int offset = addr % 0x40;   // Get the field offset within the TCD
    EDMATCD *tcd = &s->tcd[ch]; // Get TCD for the channel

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

static const MemoryRegionOps edma_ctrl_ops = {  // Define memory operations for control region
    .read = edma_ctrl_read,
    .write = edma_ctrl_write,
    .endianness = DEVICE_NATIVE_ENDIAN,
};

static const MemoryRegionOps edma_tcd_ops = {   // Define memory operations for TCD region
    .read = edma_tcd_read,
    .write = edma_tcd_write,
    .endianness = DEVICE_NATIVE_ENDIAN,
};

static void edma_init(Object *obj)
{
    S32K3EDMAState *s = S32K3_EDMA(obj);

    memory_region_init_io(&s->iomem, obj, &edma_ctrl_ops, s, "s32k3-edma", EDMA_REG_SIZE);  // Initialize control registers
    sysbus_init_mmio(SYS_BUS_DEVICE(obj), &s->iomem);   // Map control region to system bus

    memory_region_init_io(&s->tcd_mem, obj, &edma_tcd_ops, s, "s32k3-edma-tcd", 0x1000);    // Initialize TCD memory region
    sysbus_init_mmio(SYS_BUS_DEVICE(obj), &s->tcd_mem); // Map TCD region to system bus
}

static void edma_realize(DeviceState *dev, Error **errp)
{
    S32K3EDMAState *s = S32K3_EDMA(dev);
    
    /* Initialize control registers */
    s->CSR = 0;
    s->ES = 0;
    
    /* Initialize TCD structures */
    for (int i = 0; i < EDMA_NUM_CHANNELS; i++) {
        memset(&s->tcd[i], 0, sizeof(EDMATCD));
        s->CH_CSR[i] = 0;
        s->CH_DONE[i] = 0;
    }

    /* Initialize memory regions */
    memory_region_init_io(&s->iomem, OBJECT(s), &edma_ctrl_ops, s,
                          "s32k3-edma", EDMA_REG_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(s), &s->iomem);
    
    memory_region_init_io(&s->tcd_mem, OBJECT(s), &edma_tcd_ops, s,
                          "s32k3-edma-tcd", 0x1000);
    sysbus_init_mmio(SYS_BUS_DEVICE(s), &s->tcd_mem);

    /* CRITICAL: Initialize IRQ lines - one per channel */
    for (int i = 0; i < EDMA_NUM_CHANNELS; i++) {
        sysbus_init_irq(SYS_BUS_DEVICE(s), &s->irq[i]);
    }
}

static void edma_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    dc->realize = edma_realize;
    dc->desc = "S32K3x8 eDMA";
}

static const TypeInfo edma_info = { // Define type information for the eDMA device
    .name          = TYPE_S32K3_EDMA,
    .parent        = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(S32K3EDMAState),
    .instance_init = edma_init,
    .class_init    = edma_class_init,
};

static void edma_register_types(void)   // Function to register the eDMA type
{
    type_register_static(&edma_info);
}

type_init(edma_register_types)  // Register types at QEMU initialization
