#include "qemu/osdep.h"
#include "hw/dma/s32k3x8_dma.h"

// Forward declarations for internal helper functions
static void edma_transfer(S32K3EDMAState *s, int ch);
static void edma_update_irq(S32K3EDMAState *s, int ch);

// Function to trigger DMA request from external devices
void dma_trigger_request(Object *dma, int channel)
{
    S32K3EDMAState *s = S32K3_EDMA(dma);
    
    // Check that the channel number is valid
    if (channel >= 0 && channel < EDMA_NUM_CHANNELS) {
        printf("[DMA] External request triggered for channel %d\n", channel);
        
        // Only start if channel is not already active
        if (!(s->CH_CSR[channel] & 0x1)) {
            // Set START bit
            s->CH_CSR[channel] |= 0x1;  
            // Perform the actual transfer
            edma_transfer(s, channel);
        }
    }
}

// Update interrupt status for a given DMA channel
static void edma_update_irq(S32K3EDMAState *s, int ch)
{
    // Flag to determine if an IRQ should be triggered
    bool irq_pend = false;

    // If transfer is done and major loop interrupt is enabled
    if (s->CH_DONE[ch] && (s->tcd[ch].CSR & EDMA_TCD_CSR_INTMAJOR)) {
        irq_pend = true;
    }
    
    // If an error occurred
    if (s->CH_CSR[ch] & EDMA_CSR_ERROR) {
        irq_pend = true;
    }
    
    // Set or clear the interrupt line
    qemu_set_irq(s->irq[ch], irq_pend);
}

// Perform the actual DMA data transfer for the given channel
void edma_transfer(S32K3EDMAState *s, int ch)
{
    // Get the Transfer Control Descriptor for this channel
    EDMATCD *tcd = &s->tcd[ch];

    // Load TCD parameters

    // Source address
    uint32_t src = tcd->SADDR;
    // Destination address
    uint32_t dst = tcd->DADDR;
    // Current iteration count
    uint16_t citer = tcd->CITER;
    // Number of bytes per transfer
    uint32_t nbytes = tcd->NBYTES;
    // Source address offset after each transfer
    int16_t soff = tcd->SOFF;
    // Destination address offset
    int16_t doff = tcd->DOFF;
    // Final adjustment to source address
    int32_t slast = tcd->SLAST;
    // Final adjustment to destination address
    int32_t dlast_sga = tcd->DLAST_SGA;

    // If nothing to transfer, exit
    if (citer == 0 || nbytes == 0) {
        return;
    }

    // Loop through each iteration of the transfer
    for (int i = 0; i < citer; i++) {
        // Temporary buffer for generic transfers
        uint8_t data_buffer[4] = {0}; 
        
        // Transfer different data sizes
        if (nbytes == 1) {  // 8-bit
            uint8_t data;
            cpu_physical_memory_read(src, &data, 1);
            cpu_physical_memory_write(dst, &data, 1);
        } else if (nbytes == 2) {   // 16-bit 
            uint16_t data;
            cpu_physical_memory_read(src, &data, 2);
            cpu_physical_memory_write(dst, &data, 2);
        } else if (nbytes == 4) {   // 32-bit
            uint32_t data;
            cpu_physical_memory_read(src, &data, 4);
            cpu_physical_memory_write(dst, &data, 4);
        } else {    // Arbitrary size
            cpu_physical_memory_read(src, data_buffer, nbytes);
            cpu_physical_memory_write(dst, data_buffer, nbytes);
        }
        
        // Increment addresses for the next iteration
        src += soff;
        dst += doff;
    }

    // Apply final adjustments to addresses after transfer
    src += slast;
    dst += dlast_sga;

    // Store updated addresses back into TCD
    tcd->SADDR = src;
    tcd->DADDR = dst;

    // Mark the channel as completed

    // Internal DONE flag
    s->CH_DONE[ch] = 1;      
    // Set DONE bit          
    s->CH_CSR[ch] |= (1 << 1);       
    // Clear START bit 
    s->CH_CSR[ch] &= ~(1 << 0);      
    
    // Trigger interrupt if enabled
    if (tcd->CSR & EDMA_TCD_CSR_INTMAJOR) {
        edma_update_irq(s, ch);
    } 
}

// Read from DMA control registers
static uint64_t edma_ctrl_read(void *opaque, hwaddr addr, unsigned size)
{
    S32K3EDMAState *s = opaque;
    // CSR registers are from offset 0x100 to 0x180
    if (addr >= 0x100 && addr < 0x180) {
        // Determine channel from address
        int ch = (addr - 0x100) / 4;
        if (ch < 0 || ch >= EDMA_NUM_CHANNELS) return 0;
        uint32_t value = s->CH_CSR[ch];
        return value;
    }
    return 0;
}

// Write to DMA control registers
static void edma_ctrl_write(void *opaque, hwaddr addr, uint64_t val, unsigned size)
{
    S32K3EDMAState *s = opaque;
    if (addr >= 0x100 && addr < 0x180) {
        int ch = (addr - 0x100) / 4;
        uint32_t old_csr = s->CH_CSR[ch];
        
        // If DONE bit is being cleared (write-1-to-clear)
        if ((val & (1 << 1)) && (old_csr & (1 << 1))) {
            // Clear internal DONE flag
            s->CH_DONE[ch] = 0;          
            // Clear DONE bit 
            s->CH_CSR[ch] &= ~(1 << 1); 
            // Update interrupt status  
            edma_update_irq(s, ch);       
            return;  
        }
        
        // Update CSR, preventing software from setting DONE bit
        s->CH_CSR[ch] = (val & ~(1 << 1)) | (old_csr & (1 << 1));
        
        // If START bit is set and wasn't previously, start transfer
        if ((val & 0x1) && !(old_csr & 0x1)) {
            // Ensure START bit is set
            s->CH_CSR[ch] |= 0x1;  
            edma_transfer(s, ch);
        }
    }
}

// Read from TCD (Transfer Control Descriptor) memory
static uint64_t edma_tcd_read(void *opaque, hwaddr addr, unsigned size)
{
    S32K3EDMAState *s = opaque;
    // Each channel TCD is 0x40 bytes
    int ch = addr / 0x40;  
    if (ch < 0 || ch >= EDMA_NUM_CHANNELS) return 0;
    // Get the field offset within the TCD
    int offset = addr % 0x40;   
    // Get TCD for the channel
    EDMATCD *tcd = &s->tcd[ch]; 

    // Get TCD for the channel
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

// Write to TCD memory
static void edma_tcd_write(void *opaque, hwaddr addr, uint64_t val, unsigned size)
{
    S32K3EDMAState *s = opaque;
    int ch = addr / 0x40;
    int offset = addr % 0x40;
    EDMATCD *tcd = &s->tcd[ch];

    // Write to the corresponding field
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

// Define memory operations for control registers
static const MemoryRegionOps edma_ctrl_ops = {  
    .read = edma_ctrl_read,
    .write = edma_ctrl_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
};

// Define memory operations for TCD registers
static const MemoryRegionOps edma_tcd_ops = {  
    .read = edma_tcd_read,
    .write = edma_tcd_write,
    .endianness = DEVICE_NATIVE_ENDIAN,
};

// Initialize and configure the eDMA device
static void edma_realize(DeviceState *dev, Error **errp)
{
    S32K3EDMAState *s = S32K3_EDMA(dev);
    
    // Initialize global registers
    s->CSR = 0;
    s->ES = 0;
    
    // Initialize all channels
    for (int i = 0; i < EDMA_NUM_CHANNELS; i++) {
        memset(&s->tcd[i], 0, sizeof(EDMATCD));
        s->CH_CSR[i] = 0;
        s->CH_DONE[i] = 0;
    }

    // Set up control register memory mapping
    memory_region_init_io(&s->iomem, OBJECT(s), &edma_ctrl_ops, s,
                          "s32k3-edma", EDMA_REG_SIZE);
    sysbus_init_mmio(SYS_BUS_DEVICE(s), &s->iomem);
    
    // Set up TCD memory mapping
    memory_region_init_io(&s->tcd_mem, OBJECT(s), &edma_tcd_ops, s,
                          "s32k3-edma-tcd", 0x1000);
    sysbus_init_mmio(SYS_BUS_DEVICE(s), &s->tcd_mem);

    // Initialize one IRQ per channel
    for (int i = 0; i < EDMA_NUM_CHANNELS; i++) {
        sysbus_init_irq(SYS_BUS_DEVICE(s), &s->irq[i]);
    }
}

// Class initialization for eDMA device
static void edma_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    // Set the realize (init) function
    dc->realize = edma_realize;
    // Device description
    dc->desc = "S32K3x8 eDMA";
}

// Static type definition for eDMA device
static const TypeInfo edma_info = { 
    .name          = TYPE_S32K3_EDMA,
    .parent        = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(S32K3EDMAState),
    .class_init    = edma_class_init,
};

// Register eDMA device type during QEMU startup
static void edma_register_types(void)  
{
    type_register_static(&edma_info);
}

// Run registration at initialization
type_init(edma_register_types)  
