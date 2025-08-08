#include "qemu/osdep.h"
#include "hw/qdev-properties.h"
#include "hw/arm/s32k3x8.h"
#include "hw/char/s32k3x8_lpuart.h"
#include "hw/dma/s32k3x8_dma.h"
#include "hw/arm/s32k3x8_mpu.h"


/* Initialize the auxiliary RAM region @mr and map it into
 * the memory map at @base.
 */
static void make_ram(MemoryRegion *mr, const char *name,
                     hwaddr base, hwaddr size)
{
    /*
    * Initialize a SRAM region
    * 
    * memory_region_init_ram: Initializes a RAM memory region with a given size and associated error handler.
    * The error handler (&error_fatal in this case) ensures that any unrecoverable error aborts the execution.
    * 
    * Parameters:
    *     MemoryRegion *mr: Pointer to the memory region to initialize.
    *     Object *owner: Owner of the object (NULL if no owner).
    *     const char *name: Name for the memory region.
    *     uint64_t size: Size of the region in bytes.
    *     Error **errp: Pointer to a function to handle errors.
    */

    memory_region_init_ram(mr, NULL, name, size, &error_fatal);
    
    /*
    * Add the initialized RAM region as a subregion of the system memory.
    * 
    * memory_region_add_subregion: Adds a memory region to a parent memory region at the specified base address.
    * 
    * Parameters:
    *     MemoryRegion *parent: Pointer to the parent memory region (system memory).
    *     uint64_t addr: Base address where the subregion will be added.
    *     MemoryRegion *subregion: Pointer to the memory region to add.
    */

    memory_region_add_subregion(get_system_memory(), base, mr);
    
}

static void s32k3x8_common_init(MachineState *machine)          // Initializes and instantiates the machine board
{
    S32K3X8MachineState *mms = S32K3X8_MACHINE(machine);        // Cast from MachineState to specific machine state
    MachineClass *mmc = S32K3X8_MACHINE_GET_CLASS(machine);     // Retrieve the class of the machine
    MemoryRegion *system_memory = get_system_memory();          // Get a pointer to the system memory of the emulated machine
    DeviceState *armv7m;                                        // DeviceState representing the ARMv7-M processor

    if (machine->ram_size != mmc->default_ram_size) {            // Check if the RAM size matches the expected default size
        char *sz = size_to_str(mmc->default_ram_size);           // Convert the default RAM size to a string
        error_report("Invalid RAM size, should be %s", sz);     // Report an error if RAM size is incorrect
        g_free(sz);             // Free the dynamically allocated memory for the string
        exit(1);                // Exit the program due to invalid RAM size
    }

    /*
    * Initialize the system clock (SYSCLK) for the emulated machine.
    * - clock_new: Creates a new clock object ("SYSCLK") tied to the machine.
    * - clock_set_hz: Sets the frequency of the system clock to SYSCLK_FRQ.
    */
    mms->sysclk = clock_new(OBJECT(machine), "SYSCLK");
    clock_set_hz(mms->sysclk, SYSCLK_FRQ);

    // Initialize and map flash memory
    memory_region_init_rom(&mms->flash, NULL, "s32k3x8.flash", FLASH_SIZE, &error_fatal);
    memory_region_add_subregion(system_memory, FLASH_BASE_ADDRESS, &mms->flash);

    /*  
    *   SRAM Address Mapping
    *   SRAM    | START ADDRESS     | END ADDRESS
    *   SRAM0   | 0x2040 0000       | 0x2043 ffff     
    *   SRAM1   | 0x2044 0000       | 0x2047 ffff  
    *   SRAM2   | 0x2048 0000       | 0x204b ffff  
    */

    uint64_t sram_size = 0x40000; // Size of each SRAM region (256 KB)

    /* Base addresses for the SRAM regions (from datasheet) */
    uint64_t sram0_base = 0x20400000;
    uint64_t sram1_base = 0x20440000;
    uint64_t sram2_base = 0x20480000;

    // Initialize each SRAM region and map them into the system memory
    make_ram(&mms->sram0, "s32k3x8.sram0", sram0_base, sram_size);
    make_ram(&mms->sram1, "s32k3x8.sram1", sram1_base, sram_size);
    make_ram(&mms->sram2, "s32k3x8.sram2", sram2_base, sram_size);

    /*
    * 
    * Set up the ARMv7-M processor.
    * object_initialize_child: Initializes a child device for the machine.
    * It links the child device to its parent and sets the device type.
    *
    * Parameters:
    *     OBJECT(mms): The parent machine object.
    *     "armv7m": Name of the child device (the ARMv7-M CPU).
    *     &mms->armv7m: Pointer where the child device instance is stored.
    *     TYPE_ARMV7M: Type of the child device (ARMv7-M CPU).
    */

    object_initialize_child(OBJECT(mms), "armv7m", &mms->armv7m, TYPE_ARMV7M);
    armv7m = DEVICE(&mms->armv7m);  // Convert the child object to a generic device type for further interactions
    qdev_connect_clock_in(armv7m, "cpuclk", mms->sysclk);   // Connect the system clock to the CPU clock
    qdev_prop_set_string(armv7m, "cpu-type", machine->cpu_type);
    qdev_prop_set_uint32(armv7m, "num-irq", 200);

    /*
    * Link the system memory to the CPU object.
    *
    * object_property_set_link: Sets a link property, connecting the ARMv7-M device with the system memory.
    * This ensures that the CPU can access memory correctly.
    *
    * Parameters:
    *     OBJECT(&mms->armv7m): The ARMv7-M device object.
    *     "memory": Name of the property to link.
    *     OBJECT(system_memory): The system memory object to link to.
    *     &error_abort: Pointer to the error handling function.
    */

   object_property_set_link(OBJECT(&mms->armv7m), "memory", OBJECT(system_memory), &error_abort);

   /*
   * Finalize the ARMv7-M device setup on the system bus.
   *
   * sysbus_realize: finalizes the device setup, integrating it into the system bus for proper emulation.
   *
   * Parameters:
   *     SYS_BUS_DEVICE(&mms->armv7m): The ARMv7-M device to realize on the system bus.
   *     &error_fatal: Pointer to the error handling function.
   */

    sysbus_realize(SYS_BUS_DEVICE(&mms->armv7m), &error_fatal);
    
    /*
    * Load the guest kernel image into memory. 
    *
    * armv7m_load_kernel: loads the kernel image for the ARMv7-M system.
    * This must be called for any ARMv7-M board to ensure the system is properly initialized.
    * The kernel is typically placed at the base of the flash memory (where the vector table is expected).
    *
    * Parameters:
    *     cpu: The CPU to load the kernel into.
    *     kernel_filename: The filename of the kernel to load.
    *     mem_base: Base address where the kernel should be loaded.
    *     mem_size: Maximum size of the kernel image (FLASH_SIZE).
    */

    armv7m_load_kernel(ARM_CPU(first_cpu), machine->kernel_filename, 0, FLASH_SIZE);

    // Create DMA controller FIRST
    mms->dma = SYS_BUS_DEVICE(qdev_new(TYPE_S32K3_EDMA));

    // Create UART device (but don't realize it yet)
    DeviceState *uart_dev = qdev_new(TYPE_S32K3X8_LPUART);

    // Set the DMA property BEFORE realization
    if (!object_property_set_link(OBJECT(uart_dev), "dma", OBJECT(mms->dma), &error_fatal)) {
        error_report("Failed to connect UART to DMA controller");
        exit(1);
    }

    // Now realize the UART device
    mms->uart = SYS_BUS_DEVICE(uart_dev);
    sysbus_realize_and_unref(mms->uart, &error_fatal);
    sysbus_mmio_map(mms->uart, 0, 0x40328000);
    sysbus_connect_irq(mms->uart, 0, qdev_get_gpio_in(armv7m, 141));

    // Realize and map DMA controller
    sysbus_realize_and_unref(mms->dma, &error_fatal);
    sysbus_mmio_map(mms->dma, 0, 0x4020C000);
    sysbus_mmio_map(mms->dma, 1, 0x40210000);

    // Connect DMA interrupts
    const int dma_vectors[EDMA_NUM_CHANNELS] = {4, 5, 6, 7};
    for (int ch = 0; ch < EDMA_NUM_CHANNELS; ch++) {
        qemu_irq in = qdev_get_gpio_in(armv7m, dma_vectors[ch]);
        sysbus_connect_irq(mms->dma, ch, in);
    }

    // MPU initialization (unchanged)
    mms->mpu = SYS_BUS_DEVICE(qdev_new(TYPE_S32K3X8_MPU));
    sysbus_realize(mms->mpu, &error_fatal);
    sysbus_mmio_map(mms->mpu, 0, S32K3X8_MPU_BASE);
        
    
}

static void s32k3x8_class_init(ObjectClass *oc, void *data)    // Initializes the class (called once during class configuration)
{
    MachineClass *mc = MACHINE_CLASS(oc);   // Create a MACHINE_CLASS object (structure) to hold machine-specific details

    static const char * const valid_cpu_types[] = { 
        ARM_CPU_TYPE_NAME("cortex-m7"), // Defines Cortex-M7 as a valid CPU type for this machine
        NULL
    };

    mc->init = s32k3x8_common_init;                
    mc->desc = "ARM S32K3X8 Cortex-M7";         // Description of the machine
    mc->default_cpu_type = ARM_CPU_TYPE_NAME("cortex-m7"); // Default CPU type
    mc->valid_cpu_types = valid_cpu_types;     // List of valid CPU types for this machine
    mc->max_cpus = 1;                           // Maximum number of CPUs supported
    mc->default_ram_size = 1152 * KiB;         // Default RAM size (based on datasheet, page 762)
    mc->default_ram_id = "s32k3x8.ram";        // Identifier for the default RAM region
}

static const TypeInfo s32k3x8_info = {
    .name = TYPE_S32K3X8_MACHINE,
    .parent = TYPE_MACHINE,
    .instance_size = sizeof(S32K3X8MachineState),    
    .class_size = sizeof(MachineClass),     
    .class_init = s32k3x8_class_init,       // Class initialization function for machine configuration
};

static void s32k3x8_machine_init(void)
{
    type_register_static(&s32k3x8_info);       // Register and initialize the machine type with QEMU's type system
}

type_init(s32k3x8_machine_init);  // Invoke machine type initialization when the program starts