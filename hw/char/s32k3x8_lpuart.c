#include "hw/char/s32k3x8_lpuart.h"
#include "hw/sysbus.h"
#include "qemu/units.h"
#include "qemu/error-report.h"
#include "qemu/log.h"
#include "hw/irq.h"
#include "qemu/osdep.h"
#include "qom/object.h"
#include "hw/qdev-properties.h"

/* Forward declaration per DMA trigger function */
void dma_trigger_request(Object *dma, int channel);

/* Forward declarations */
static uint64_t lpuart_read(void *opaque, hwaddr addr, unsigned size);
static void lpuart_write(void *opaque, hwaddr addr, uint64_t val, unsigned size);
static void lpuart_update_irq(S32K3X8LpuartState *s);

/* Define MMIO operations for the UART device */
static const MemoryRegionOps lpuart_ops = {
    .read = lpuart_read,
    .write = lpuart_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
};

/* Update interrupt status based on current UART state */
static void lpuart_update_irq(S32K3X8LpuartState *s)
{
    bool irq_pending = false;
    
    /* Check for transmit data register empty interrupt */
    if ((s->status & LPUART_STATUS_TDRE) && (s->control & LPUART_CTRL_TIE)) {
        irq_pending = true;
    }
    
    /* Check for transmission complete interrupt */
    if ((s->status & LPUART_STATUS_TC) && (s->control & LPUART_CTRL_TCIE)) {
        irq_pending = true;
    }
    
    /* Check for receive data register full interrupt */
    if ((s->status & LPUART_STATUS_RDRF) && (s->control & LPUART_CTRL_RIE)) {
        irq_pending = true;
    }
    
    /* Check for idle line interrupt */
    if ((s->status & LPUART_STATUS_IDLE) && (s->control & LPUART_CTRL_ILIE)) {
        irq_pending = true;
    }
    
    /* Update the IRQ line state */
    qemu_set_irq(s->irq, irq_pending);
}

/*
 * MMIO read callback for the UART registers
 */
static uint64_t lpuart_read(void *opaque, hwaddr addr, unsigned size)
{
    S32K3X8LpuartState *s = opaque;

    switch (addr) {
        case S32K3X8_LPUART_BAUD:
            return s->baud_rate;
            
        case S32K3X8_LPUART_CTRL:
            return s->control;
            
        case S32K3X8_LPUART_STAT:
            return s->status;
            
        case S32K3X8_LPUART_DATA:
            /* Reading DATA register clears RDRF flag */
            if (s->status & LPUART_STATUS_RDRF) {
                s->status &= ~LPUART_STATUS_RDRF;
                lpuart_update_irq(s);
            }
            return s->rx_data;
            
        default:
            return 0;
    }
}

/*
 * MMIO write callback for the UART registers
 */
static void lpuart_write(void *opaque, hwaddr addr, uint64_t val, unsigned size)
{
    S32K3X8LpuartState *s = opaque;
    
    switch (addr) {
        case S32K3X8_LPUART_BAUD:
            s->baud_rate = val;
            break;

        case S32K3X8_LPUART_CTRL:
            s->control = val;
            lpuart_update_irq(s); /* Update interrupt state after control register change */
            break;

        case S32K3X8_LPUART_DATA:
            s->tx_data = val;
            s->status &= ~(LPUART_STATUS_TDRE | LPUART_STATUS_TC);
            
            // Trigger DMA if enabled
            if (s->dma && (s->control & LPUART_CTRL_DMA_EN)) {
                dma_trigger_request(s->dma, DMA_CHANNEL_UART_TX);
            } else {
                // Fallback to non-DMA (manual) transmission
                fputc((char)val, s->output);
                s->status |= LPUART_STATUS_TDRE | LPUART_STATUS_TC;
            }
            if (s->control & LPUART_CTRL_LOOPBACK) {
                lpuart_simulate_rx_data(s, (uint8_t)val);
            }
            lpuart_update_irq(s);
            break;

        case S32K3X8_LPUART_STAT:
            /* Writing to STAT register clears specific flags (write-1-to-clear) */
            if (val & LPUART_STATUS_TC) {
                s->status &= ~LPUART_STATUS_TC;
            }
            if (val & LPUART_STATUS_IDLE) {
                s->status &= ~LPUART_STATUS_IDLE;
            }
            if (val & LPUART_STATUS_OR) {
                s->status &= ~LPUART_STATUS_OR;
            }
            if (val & LPUART_STATUS_NF) {
                s->status &= ~LPUART_STATUS_NF;
            }
            if (val & LPUART_STATUS_FE) {
                s->status &= ~LPUART_STATUS_FE;
            }
            if (val & LPUART_STATUS_PF) {
                s->status &= ~LPUART_STATUS_PF;
            }
            lpuart_update_irq(s);
            break;

        default:
            break;
    }
}
void lpuart_simulate_rx_data(S32K3X8LpuartState *s, uint8_t data)
{
    // Simulate external data arriving at UART RX
    s->rx_data = data;                        // Put data in RX register
    s->status |= LPUART_STATUS_RDRF;          // Set "RX Data Register Full" flag
    
    
    // If RX DMA is enabled, trigger DMA request
    if (s->dma && (s->control & LPUART_CTRL_DMA_RX_EN)) {
        dma_trigger_request(s->dma, DMA_CHANNEL_UART_RX);
    }
    
    // Update interrupt status
    lpuart_update_irq(s);
}

/*
 * Realize (initialize) the UART device
 */

 static void lpuart_realize(DeviceState *dev, Error **errp)
 {
     S32K3X8LpuartState *s = S32K3X8_LPUART(dev);
 
     /* Set initial UART state according to datasheet reset values */
     s->baud_rate = 0x0F000004;  /* Reset value from datasheet */
     s->control = 0x00000000;    /* All interrupts disabled by default */
     s->status = LPUART_STATUS_TDRE | LPUART_STATUS_TC;  /* Ready to transmit */
     s->tx_data = 0;
     s->rx_data = 0;
     s->output = stdout; /* Output stream (stdout by default) */
 
     /* Register the MMIO region for this device */
     memory_region_init_io(&s->mem, OBJECT(s), &lpuart_ops, s,
                           "s32k3x8_lpuart", 0x1000);
     sysbus_init_mmio(SYS_BUS_DEVICE(s), &s->mem);
 
     /* Initialize the IRQ line for the device */
     sysbus_init_irq(SYS_BUS_DEVICE(s), &s->irq);
 }

/*
 * Initialize the UART device class
 */
static void lpuart_class_init(ObjectClass *klass, void *data)
{
    DeviceClass *dc = DEVICE_CLASS(klass);
    dc->realize = lpuart_realize;
    dc->desc = "S32K3X8 LPUART";
    object_class_property_add_link(klass, "dma", TYPE_S32K3_EDMA,
                               offsetof(S32K3X8LpuartState, dma),
                               qdev_prop_allow_set_link_before_realize,
                               OBJ_PROP_LINK_STRONG);

    
}

static const TypeInfo lpuart_class_info = {
    .name = TYPE_S32K3X8_LPUART,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(S32K3X8LpuartState),
    .class_init = lpuart_class_init,
};

static void lpuart_register_types(void)
{
    type_register_static(&lpuart_class_info);
}

type_init(lpuart_register_types);