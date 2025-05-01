#include "hw/arm/s32k3x8.h"
#include "hw/char/s32k3x8_lpuart.h"
#include "hw/dma/s32k3x8_dma.h"

/* Initialize the auxiliary RAM region @mr and map it into
 * the memory map at @base.
 */
static void make_ram(MemoryRegion *mr, const char *name,
                     hwaddr base, hwaddr size)
{
    /*
    * Initialize the SRAM regions
    * 
    * memory_region_init_ram: Initializes a RAM memory region with a specified size and error handler.
    * 
    * Parameters:
    *     MemoryRegion *mr: Pointer to the memory region to initialize.
    *     Object *owner: Owner of the object (NULL if no owner).
    *     const char *name: Name for the memory region.
    *     uint64_t size: Size of the region in bytes.
    *     Error **errp: Pointer for error handling.
    */
    memory_region_init_ram(mr, NULL, name, size, &error_fatal);
    
    /*
    * Add the SRAM regions to the global memory
    * 
    * memory_region_add_subregion: Adds a memory region to a parent memory region at a specified base address.
    * 
    * Parameters:
    *     MemoryRegion *parent: The parent memory region to which the subregion will be added.
    *     uint64_t addr: Base address for the subregion.
    *     MemoryRegion *subregion: Pointer to the subregion to add.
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
    * Initializes the system clock (SYSCLK) for the emulated machine.
    * mms->sysclk = clock_new(OBJECT(machine), "SYSCLK"): Creates a new "clock" object named "SYSCLK" for the machine.
    * clock_set_hz(mms->sysclk, SYSCLK_FRQ): Sets the system clock frequency to the specified SYSCLK_FRQ.
    */
    mms->sysclk = clock_new(OBJECT(machine), "SYSCLK");
    clock_set_hz(mms->sysclk, SYSCLK_FRQ);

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

    make_ram(&mms->sram0, "s32k3x8.sram0", sram0_base, sram_size);
    make_ram(&mms->sram1, "s32k3x8.sram1", sram1_base, sram_size);
    make_ram(&mms->sram2, "s32k3x8.sram2", sram2_base, sram_size);

    /*
    * object_initialize_child: Initializes a child object for an emulated device and links it to its parent object.
    *
    * Parameters:
    *     OBJECT(mms): Parent object (the emulated machine).
    *     "armv7m": Name of the child device (the ARMv7-M CPU).
    *     &mms->armv7m: Pointer to the child device instance.
    *     TYPE_ARMV7M: Type of the child device (ARMv7-M CPU).
    */
    object_initialize_child(OBJECT(mms), "armv7m", &mms->armv7m, TYPE_ARMV7M);
    armv7m = DEVICE(&mms->armv7m);  // Convert the child object to a generic device type for further interactions
    qdev_connect_clock_in(armv7m, "cpuclk", mms->sysclk);   // Connect the system clock to the CPU clock
    qdev_prop_set_string(armv7m, "cpu-type", machine->cpu_type);

    /*
    * object_property_set_link: Sets a link property for an object, establishing a relationship between objects.
    *
    * Parameters:
    *     OBJECT(&mms->armv7m): The ARMv7-M device object.
    *     "memory": Name of the property to link.
    *     OBJECT(system_memory): The system memory object to link to.
    *     &error_abort: Pointer to the error handling function.
    */
   object_property_set_link(OBJECT(&mms->armv7m), "memory", OBJECT(system_memory), &error_abort);

   /*
   * sysbus_realize: Finalizes and realizes a device on the system bus, preparing it for emulation.
   *
   * Parameters:
   *     SYS_BUS_DEVICE(&mms->armv7m): The ARMv7-M device to realize on the system bus.
   *     &error_fatal: Pointer to the error handling function.
   */
    sysbus_realize(SYS_BUS_DEVICE(&mms->armv7m), &error_fatal);
    
    /*
    * armv7m_load_kernel: Loads the guest kernel image into memory for an ARMv7-M system.
    * This must be called for any ARMv7-M board to ensure the system is properly initialized.
    *
    * Parameters:
    *     cpu: The target CPU.
    *     kernel_filename: The filename of the kernel to load.
    *     mem_base: The base address to load the kernel image at (typically where the CPU expects its vector table).
    *     mem_size: The maximum size of the image to load.
    */
    armv7m_load_kernel(ARM_CPU(first_cpu), machine->kernel_filename, 0, FLASH_SIZE);
    S32K3X8MachineState *s = S32K3X8_MACHINE(machine);

    // UART
    s->uart = sysbus_create_simple(TYPE_S32K3X8EVB_UART, 0x40328000 , NULL);

    qdev_init_gpio_out(DEVICE(s->uart), &s->irq, 1);

    // DMA
    s->dma = SYS_BUS_DEVICE(qdev_new(TYPE_S32K3_EDMA));
    sysbus_realize_and_unref(s->dma, &error_fatal);
    // Map the first region: EDMA control registers (CSR etc.)
    sysbus_mmio_map(s->dma, 0, 0x4020C000);
    // Map the second region: TCD descriptors
    sysbus_mmio_map(s->dma, 1, 0x40210000);

    
}

static void s32k3x8_class_init(ObjectClass *oc, void *data)    // Initializes the class (called once during class configuration)
{
    MachineClass *mc = MACHINE_CLASS(oc);   // Create a MACHINE_CLASS object (structure) to hold machine-specific details

    static const char * const valid_cpu_types[] = { // Valid CPU types for the machine, here we use Cortex-M7
        ARM_CPU_TYPE_NAME("cortex-m7"),
        NULL
    };

    mc->init = s32k3x8_common_init;                
    mc->desc = "ARM S32K3X8 Cortex-M7";         // Description of the machine
    mc->default_cpu_type = ARM_CPU_TYPE_NAME("cortex-m7"); // Default CPU type
    mc->valid_cpu_types = valid_cpu_types;     // List of valid CPU types for this machine
    mc->max_cpus = 1;                           // Maximum number of CPUs supported
    mc->default_ram_size = 1152 * KiB;         // Default RAM size (based on datasheet, page 762)
    mc->default_ram_id = "s32k3x8.ram";        // Default RAM identifier
}

static const TypeInfo s32k3x8_info = {
    .name = TYPE_S32K3X8_MACHINE,
    .parent = TYPE_MACHINE,
    .instance_size = sizeof(S32K3X8MachineState),    
    .class_size = sizeof(MachineClass),     
    .class_init = s32k3x8_class_init,       // Class initialization function
};

static void s32k3x8_machine_init(void)
{
    type_register_static(&s32k3x8_info);      // Register the machine type with QEMU's type system
}

type_init(s32k3x8_machine_init);  // Initialize the machine type when the program starts

/*
static void netduinoplus2_machine_init(MachineClass *mc)
{
    static const char * const valid_cpu_types[] = { // Valid CPU types for the machine, here we use Cortex-M7
        ARM_CPU_TYPE_NAME("cortex-m7"),
        NULL
    };

    mc->init = s32k3x8_common_init;                
    mc->desc = "ARM S32K3X8 Cortex-M7";         // Description of the machine
    mc->default_cpu_type = ARM_CPU_TYPE_NAME("cortex-m7"); // Default CPU type
    mc->valid_cpu_types = valid_cpu_types;     // List of valid CPU types for this machine
    mc->max_cpus = 1;                           // Maximum number of CPUs supported
    mc->default_ram_size = 1152 * KiB;         // Default RAM size (based on datasheet, page 762)
    mc->default_ram_id = "s32k3x8.ram";        // Default RAM identifier
}

DEFINE_MACHINE("s32k3x8", netduinoplus2_machine_init)
*/
