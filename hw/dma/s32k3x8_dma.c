#include "qemu/osdep.h"
#include "hw/dma/s32k3x8_dma.h"
#include "exec/memory.h" 

static void edma_transfer(S32K3EDMAState *s, int ch);
static void edma_update_irq(S32K3EDMAState *s, int ch);

/* Function to trigger DMA request from external devices (like UART) */
void dma_trigger_request(Object *dma, int channel)
{
    S32K3EDMAState *s = S32K3_EDMA(dma);
    
    if (channel >= 0 && channel < EDMA_NUM_CHANNELS) {
        printf("[DMA] External request triggered for channel %d\n", channel);
        
        /* Only start if channel is not already active */
        if (!(s->CH_CSR[channel] & 0x1)) {
            s->CH_CSR[channel] |= 0x1;  /* Set START bit */
            edma_transfer(s, channel);
        }
    }
}

static void edma_update_irq(S32K3EDMAState *s, int ch)
{
    bool irq_pend = false;

    /* Interrupt on major-loop-complete? */
    if (s->CH_DONE[ch] && (s->tcd[ch].CSR & EDMA_TCD_CSR_INTMAJOR)) {
        irq_pend = true;
        //printf("DMA CH%d: IRQ pending (DONE=%d, INTMAJOR=%d)\n", 
               //ch, s->CH_DONE[ch], !!(s->tcd[ch].CSR & EDMA_TCD_CSR_INTMAJOR));
    }
    
    /* Error conditions */
    if (s->CH_CSR[ch] & EDMA_CSR_ERROR) {
        irq_pend = true;
        //printf("DMA CH%d: Error interrupt pending\n", ch);
    }
    
    //printf("DMA CH%d: Setting IRQ to %s\n", ch, irq_pend ? "HIGH" : "LOW");
    qemu_set_irq(s->irq[ch], irq_pend);
}

void edma_transfer(S32K3EDMAState *s, int ch)
{
    EDMATCD *tcd = &s->tcd[ch];

    uint32_t src = tcd->SADDR;
    uint32_t dst = tcd->DADDR;
    uint16_t citer = tcd->CITER;
    uint16_t nbytes = tcd->NBYTES;
    int16_t soff = tcd->SOFF;
    int16_t doff = tcd->DOFF;
    int32_t slast = tcd->SLAST;
    int32_t dlast_sga = tcd->DLAST_SGA;

    //printf("DMA CH%d: Transfer config - CITER=%d, NBYTES=%d, SADDR=0x%08X, DADDR=0x%08X\n",
           //ch, citer, nbytes, src, dst);

    if (citer == 0 || nbytes == 0) {
        //printf("DMA CH%d: Invalid transfer parameters, aborting\n", ch);
        return;
    }

    // Perform the actual transfer
    for (int i = 0; i < citer; i++) {
        uint8_t data_buffer[4] = {0}; // Buffer per gestire diversi tipi di dato
        
        // CORREZIONE: Gestisci diversi tipi di trasferimento
        if (nbytes == 1) {
            // 8-bit transfer
            uint8_t data;
            cpu_physical_memory_read(src, &data, 1);
            cpu_physical_memory_write(dst, &data, 1);
            //printf("DMA CH%d: 8-bit transfer 0x%02X from 0x%08X to 0x%08X (iter %d/%d)\n",
                   //ch, data, src, dst, i+1, citer);
        } else if (nbytes == 2) {
            // 16-bit transfer
            uint16_t data;
            cpu_physical_memory_read(src, &data, 2);
            cpu_physical_memory_write(dst, &data, 2);
            //printf("DMA CH%d: 16-bit transfer 0x%04X from 0x%08X to 0x%08X (iter %d/%d)\n",
                   //ch, data, src, dst, i+1, citer);
        } else if (nbytes == 4) {
            // 32-bit transfer
            uint32_t data;
            cpu_physical_memory_read(src, &data, 4);
            cpu_physical_memory_write(dst, &data, 4);
            //printf("DMA CH%d: 32-bit transfer 0x%08X from 0x%08X to 0x%08X (iter %d/%d)\n",
                   //ch, data, src, dst, i+1, citer);
        } else {
            // Generic transfer
            cpu_physical_memory_read(src, data_buffer, nbytes);
            cpu_physical_memory_write(dst, data_buffer, nbytes);
            //printf("DMA CH%d: Generic transfer %d bytes from 0x%08X to 0x%08X (iter %d/%d)\n",
                   //ch, nbytes, src, dst, i+1, citer);
        }
        
        src += soff;
        dst += doff;
    }

    // Apply final address adjustments
    src += slast;
    dst += dlast_sga;

    // Update TCD with final addresses
    tcd->SADDR = src;
    tcd->DADDR = dst;

    // Set completion status
    s->CH_DONE[ch] = 1;                // Set internal DONE flag
    s->CH_CSR[ch] |= (1 << 1);         // Set DONE bit in CSR
    s->CH_CSR[ch] &= ~(1 << 0);        // Clear START bit
    
    //printf("DMA CH%d: Transfer completed. Final CSR = 0x%08X\n", 
           //ch, s->CH_CSR[ch]);
    
    // Only trigger interrupt if INTMAJOR is enabled
    if (tcd->CSR & EDMA_TCD_CSR_INTMAJOR) {
        //printf("DMA CH%d: Triggering interrupt (INTMAJOR enabled)\n", ch);
        edma_update_irq(s, ch);
    } else {
        //printf("DMA CH%d: No interrupt (INTMAJOR disabled)\n", ch);
    }
}

static uint64_t edma_ctrl_read(void *opaque, hwaddr addr, unsigned size)
{
    S32K3EDMAState *s = opaque;
    if (addr >= 0x100 && addr < 0x180) {
        int ch = (addr - 0x100) / 4;
        uint32_t value = s->CH_CSR[ch];
        //printf("DMA: Reading CH_CSR[%d] = 0x%08X (from addr 0x%08X)\n", 
               //ch, value, (uint32_t)addr);
        return value;
    }
    //printf("DMA: Read from invalid address 0x%08X\n", (uint32_t)addr);
    return 0;
}

static void edma_ctrl_write(void *opaque, hwaddr addr, uint64_t val, unsigned size)
{
    S32K3EDMAState *s = opaque;
    if (addr >= 0x100 && addr < 0x180) {
        int ch = (addr - 0x100) / 4;
        
        //printf("DMA: Writing 0x%08X to CH_CSR[%d] (addr 0x%08X)\n", 
               //(uint32_t)val, ch, (uint32_t)addr);
        
        uint32_t old_csr = s->CH_CSR[ch];
        
        // Handle DONE bit clearing (write-1-to-clear)
        if ((val & (1 << 1)) && (old_csr & (1 << 1))) {
            //printf("DMA CH%d: Software clearing DONE bit\n", ch);
            s->CH_DONE[ch] = 0;           // Clear internal DONE flag
            s->CH_CSR[ch] &= ~(1 << 1);   // Clear DONE bit
            edma_update_irq(s, ch);       // Update interrupt status
            return;  // Don't process other bits when clearing DONE
        }
        
        // Store the new CSR value (but don't allow software to SET the DONE bit)
        s->CH_CSR[ch] = (val & ~(1 << 1)) | (old_csr & (1 << 1));
        
        //printf("DMA CH%d: CSR updated from 0x%08X to 0x%08X\n", 
               //ch, old_csr, s->CH_CSR[ch]);
        
        // Check if START bit is being set
        if ((val & 0x1) && !(old_csr & 0x1)) {
            //printf("DMA CH%d: START bit set, initiating transfer\n", ch);
            s->CH_CSR[ch] |= 0x1;  // Ensure START bit is set
            edma_transfer(s, ch);
        }
    } else {
        //printf("DMA: Write to invalid address 0x%08X\n", (uint32_t)addr);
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
    .class_init    = edma_class_init,
};

static void edma_register_types(void)   // Function to register the eDMA type
{
    type_register_static(&edma_info);
}

type_init(edma_register_types)  // Register types at QEMU initialization
