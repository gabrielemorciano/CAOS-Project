#include "qemu/osdep.h"
#include "hw/arm/s32k3x8.h"

// Initialize the auxiliary RAM region @mr and map it into the memory map at @base
static void make_ram(MemoryRegion *mr, const char *name,
                     hwaddr base, hwaddr size)
{
    //  Initialize a SRAM region
    memory_region_init_ram(mr, NULL, name, size, &error_fatal);
    
    //  Add the initialized RAM region as a subregion of the system memory.
    memory_region_add_subregion(get_system_memory(), base, mr);
    
}

// Initializes and instantiates the machine board
static void s32k3x8_common_init(MachineState *machine)          
{
    // Cast from MachineState to specific machine state
    S32K3X8MachineState *mms = S32K3X8_MACHINE(machine); 
    // Retrieve the class of the machine
    MachineClass *mmc = S32K3X8_MACHINE_GET_CLASS(machine);  
    // Get a pointer to the system memory of the emulated machine
    MemoryRegion *system_memory = get_system_memory();      
    // DeviceState representing the ARMv7-M processor
    DeviceState *armv7m;                                        

    // Check if the RAM size matches the expected default size
    if (machine->ram_size != mmc->default_ram_size) {       
        // Convert the default RAM size to a string
        char *sz = size_to_str(mmc->default_ram_size);     
        // Report an error if RAM size is incorrect
        error_report("Invalid RAM size, should be %s", sz);
        // Free the dynamically allocated memory for the string
        g_free(sz);             
        // Exit the program due to invalid RAM size
        exit(1);                
    }

    //  Initialize the system clock (SYSCLK) for the emulated machine.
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


    // Initialize each SRAM region and map them into the system memory
    make_ram(&mms->sram0, "s32k3x8.sram0", SRAM0_BASE, SRAM_SIZE);
    make_ram(&mms->sram1, "s32k3x8.sram1", SRAM1_BASE, SRAM_SIZE);
    make_ram(&mms->sram2, "s32k3x8.sram2", SRAM2_BASE, SRAM_SIZE);

    //Set up the ARMv7-M processor
    object_initialize_child(OBJECT(mms), "armv7m", &mms->armv7m, TYPE_ARMV7M);
    // Convert the child object to a generic device type for further interactions
    armv7m = DEVICE(&mms->armv7m);  
    // Connect the system clock to the CPU clock
    qdev_connect_clock_in(armv7m, "cpuclk", mms->sysclk);   
    qdev_prop_set_string(armv7m, "cpu-type", machine->cpu_type);
    qdev_prop_set_uint32(armv7m, "num-irq", 200);

    //  Link the system memory to the CPU object
    object_property_set_link(OBJECT(&mms->armv7m), "memory", OBJECT(system_memory), &error_abort);

    //  Finalize the ARMv7-M device setup on the system bus
    sysbus_realize(SYS_BUS_DEVICE(&mms->armv7m), &error_fatal);
    
    //  Load the guest kernel image into memory
    armv7m_load_kernel(ARM_CPU(first_cpu), machine->kernel_filename, 0, FLASH_SIZE);

    // Create DMA controller FIRST (realize & map it BEFORE the UART)
    mms->dma = SYS_BUS_DEVICE(qdev_new(TYPE_S32K3_EDMA));

    // Realize and map DMA controller immediately so that other devices can link to it
    sysbus_realize_and_unref(mms->dma, &error_fatal);
    sysbus_mmio_map(mms->dma, 0, EDMA_BASE_ADDR);
    sysbus_mmio_map(mms->dma, 1, TCD_BASE_ADDR);

    // Connect DMA interrupts
    const int dma_vectors[EDMA_NUM_CHANNELS] = {4, 5, 6, 7};
    for (int ch = 0; ch < EDMA_NUM_CHANNELS; ch++) {
        qemu_irq in = qdev_get_gpio_in(armv7m, dma_vectors[ch]);
        sysbus_connect_irq(mms->dma, ch, in);
    }

    // Create UART device
    DeviceState *uart_dev = qdev_new(TYPE_S32K3X8_LPUART);

    // Set the DMA property BEFORE realization -- now DMA object is already realized so link will be concrete
    if (!object_property_set_link(OBJECT(uart_dev), "dma", OBJECT(mms->dma), &error_fatal)) {
        error_report("Failed to connect UART to DMA controller");
        exit(1);
    }

    // Realize the UART device
    mms->uart = SYS_BUS_DEVICE(uart_dev);
    sysbus_realize_and_unref(mms->uart, &error_fatal);
    sysbus_mmio_map(mms->uart, 0, S32K3X8_LPUART0_BASE);
    sysbus_connect_irq(mms->uart, 0, qdev_get_gpio_in(armv7m, 141));
    

    // MPU initialization
    mms->mpu = SYS_BUS_DEVICE(qdev_new(TYPE_S32K3X8_MPU));
    sysbus_realize(mms->mpu, &error_fatal);
    sysbus_mmio_map(mms->mpu, 0, S32K3X8_MPU_BASE);
        
    
}

// Initializes the class (called once during class configuration)
static void s32k3x8_class_init(ObjectClass *oc, void *data)    
{
    // Create a MACHINE_CLASS object (structure) to hold machine-specific details
    MachineClass *mc = MACHINE_CLASS(oc);   

    static const char * const valid_cpu_types[] = {
        // Defines Cortex-M7 as a valid CPU type for this machine
        ARM_CPU_TYPE_NAME("cortex-m7"), 
        NULL
    };

    mc->init = s32k3x8_common_init;             
    // Description of the machine
    mc->desc = "ARM S32K3X8 Cortex-M7";         
    // Default CPU type
    mc->default_cpu_type = ARM_CPU_TYPE_NAME("cortex-m7"); 
    // List of valid CPU types for this machine
    mc->valid_cpu_types = valid_cpu_types;     
     // Maximum number of CPUs supported
    mc->max_cpus = 1;                          
    // Default RAM size
    mc->default_ram_size = DEFAULT_RAM_SIZE;   
    // Identifier for the default RAM region
    mc->default_ram_id = "s32k3x8.ram";        
}

static const TypeInfo s32k3x8_info = {
    .name = TYPE_S32K3X8_MACHINE,
    .parent = TYPE_MACHINE,
    .instance_size = sizeof(S32K3X8MachineState),    
    .class_size = sizeof(MachineClass),     
    // Class initialization function for machine configuration
    .class_init = s32k3x8_class_init,       
};

static void s32k3x8_machine_init(void)
{
    // Register and initialize the machine type with QEMU's type system
    type_register_static(&s32k3x8_info);       
}

// Invoke machine type initialization when the program starts
type_init(s32k3x8_machine_init);  
