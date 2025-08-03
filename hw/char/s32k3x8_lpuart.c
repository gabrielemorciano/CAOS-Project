#include "hw/char/s32k3x8_lpuart.h"
#include "hw/sysbus.h"
#include "qemu/units.h"
#include "qemu/error-report.h"
#include "qemu/log.h"
#include "hw/irq.h"

/* Define MMIO operations for the UART device.
*
* This structure specifies the read/write callbacks and the
* endianness for the memory-mapped I/O region of the device
*/
static const MemoryRegionOps lpuart_ops = {
    .read = lpuart_read,
    .write = lpuart_write,
    .endianness = DEVICE_LITTLE_ENDIAN,
};

/*
 * MMIO read callback for the UART registers.
 *
 * Handles register reads by checking the address and returning
 * the corresponding value from the UART state.
 *
 * Parameters:
 *   opaque - Pointer to the UART state.
 *   addr   - Offset address of the register within the device.
 *   size   - Size of the read access.
 *
 * Returns:
 *   A 64-bit value read from the corresponding register.
 */
uint64_t lpuart_read(void *opaque, hwaddr addr, unsigned size) {
    S32K3X8LpuartState *s = opaque;

    switch (addr) {
        case S32K3X8_LPUART_BAUD: // BAUD RATE register
            return s->baud_rate;
        case S32K3X8_LPUART_CTRL: // CONTROL register
            return s->control;
        case S32K3X8_LPUART_STAT: // STATUS register
            return s->status;  // Return current status
        case S32K3X8_LPUART_DATA: // DATA (Dummy read)
            return s->data;
        default:
            return 0;
    }
}

/*
 * MMIO write callback for the UART registers.
 *
 * Processes register writes by updating the UART state and performing
 * necessary actions such as logging output, handling interrupts, or clearing flags.
 *
 * Parameters:
 *   opaque - Pointer to the UART state.
 *   addr   - Offset address of the register within the device.
 *   val    - Value to write to the register.
 *   size   - Size of the write access.
 */
void lpuart_write(void *opaque, hwaddr addr, uint64_t val, unsigned size)
{
    S32K3X8LpuartState *s = opaque;
    
    switch (addr) {
        case S32K3X8_LPUART_BAUD: // BAUD RATE register
            s->baud_rate = val;
            break;

        case S32K3X8_LPUART_CTRL: // CONTROL register
            s->control = val;
            s->interrupt_enabled = (val & LPUART_CTRL_INTERRUPT_ENABLE) != 0;
            break;

        case S32K3X8_LPUART_DATA: // DATA register (transmit character)
            s->data = val;  // Store the value written to the DATA register

            // Clear the TX_COMPLETE flag first to indicate transmission is in progress
            s->status &= ~LPUART_STATUS_TX_COMPLETE;

            // Clear the interrupt line to signal that no interrupt is currently pending
            qemu_set_irq(s->irq, 0); 

            // Write to stdout 
            if (s->output) {
                fputc((char)val, s->output);    // Write the character to the output stream
                fflush(s->output);  // Immediately flush the output to ensure it's displayed
            }

            // Mark the transmission as complete and check if an interrupt should be triggered
            s->status |= LPUART_STATUS_TX_COMPLETE;

            if (s->interrupt_enabled) {
                qemu_set_irq(s->irq, 1);  // Reassert the IRQ to notify that transmission is complete
            }

            break;

        case S32K3X8_LPUART_STAT: // STATUS register (writing clears TX_COMPLETE flag)
            s->status &= ~LPUART_STATUS_TX_COMPLETE; // Clear TX COMPLETE
            break;

        default:
            break;
    }
} // <-- AGGIUNGI questa parentesi che mancava!

/*
 * Realize (initialize) the UART device.
 *
 * This function is invoked when the device is created. It sets
 * the initial state, registers the MMIO region, sets up IRQs, and
 * maps the MMIO region into the system's address space.
 *
 * Parameters:
 *   dev  - The device state for the UART.
 *   errp - Pointer to error reporting structure.
 */
void lpuart_realize(DeviceState *dev, Error **errp) {
    S32K3X8LpuartState *state = S32K3X8_LPUART(dev); // Rinominato da 's' a 'state'

    // Set initial UART state
    state->baud_rate = 115200;
    state->control = 0;
    state->status = LPUART_STATUS_TX_COMPLETE;  // Start in TX ready state
    state->data = 0;
    state->output = stdout; // Output goes to standard output

    // Register the MMIO region for this device
    memory_region_init_io(&state->mem, OBJECT(state), &lpuart_ops, state,
                          "s32k3x8_lpuart", 0x1000);
    sysbus_init_mmio(SYS_BUS_DEVICE(state), &state->mem);

    // Initialize the IRQ line for the device
    sysbus_init_irq(SYS_BUS_DEVICE(state), &state->irq); 

    // Map MMIO region to base address
    sysbus_mmio_map(SYS_BUS_DEVICE(state), 0, S32K3X8_LPUART0_BASE);
}

/*
 * Initialize the UART device class.
 *
 * Sets the realize function for the device, which is called during
 * device instantiation.
 *
 * Parameters:
 *   klass - The object class for the UART device.
 *   data  - Additional data.
 */
void lpuart_class_init(ObjectClass *klass, void *data) {
    DeviceClass *dc = DEVICE_CLASS(klass);
    dc->realize = lpuart_realize;
}

/* 
 * Type registration information for the UART device.
 *
 * This structure registers the device type and links the class initialization.
 */
static const TypeInfo lpuart_class_info = {
    .name = TYPE_S32K3X8_LPUART,
    .parent = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(S32K3X8LpuartState),
    .class_init = lpuart_class_init,
};

/*
 * Register the UART device type in QEMU's type system.
 *
 * This function is auto-invoked during QEMU startup.
 */
static void lpuart_register_types(void) {
    type_register_static(&lpuart_class_info);
}

type_init(lpuart_register_types);