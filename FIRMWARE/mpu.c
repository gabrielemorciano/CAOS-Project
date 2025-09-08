#include "uart.h"

// MPU register addresses
// MPU Type register (number of regions, etc.)
#define MPU_TYPE    (*((volatile uint32_t*)0xE000ED90))
// MPU Control register (enable, default map, NMI settings)
#define MPU_CTRL    (*((volatile uint32_t*)0xE000ED94))
// MPU Region Number register (selects which region to configure)
#define MPU_RNR     (*((volatile uint32_t*)0xE000ED98))
// MPU Region Base Address register
#define MPU_RBAR    (*((volatile uint32_t*)0xE000ED9C))
// MPU Region Attribute and Size register
#define MPU_RASR    (*((volatile uint32_t*)0xE000EDA0))

// System Control Block registers
#define SCB_SHCSR   (*((volatile uint32_t*)0xE000ED24))

// Memory regions from linker script
// These represent memory region boundaries in RAM/FLASH
extern uint32_t _sbss, _ebss;   // Start/end of .bss section
extern uint32_t __StackLimit;   // Lowest address of the stack
extern uint32_t __StackTop; // Highest address of the stack
extern uint32_t _heap_bottom;   // Start of heap
extern uint32_t _heap_top;  // End of heap

// Helper function to calculate region size encoding
// ARM MPU expects SIZE = log2(region_size) - 1
static uint32_t mpu_size_encode(uint32_t size) {
    uint32_t power = 0;
    uint32_t temp = size >> 1;
    // Count how many times we can shift until reaching 0
    while (temp > 0) {
        power++;
        temp >>= 1;
    }
    // Adjust for MPU encoding rule
    return power - 1;  
}

// MPU Initialization
void mpu_init(void) {
    uart_printf("Configuring MPU...\n");

    // Disable MPU before configuration
    MPU_CTRL = 0;
    
    // Enable memory management faults
    SCB_SHCSR |= (1 << 16);  
    
    // Ensure ordering of memory operations
    __asm volatile ("dsb");
    __asm volatile ("isb");

    // Region 0: FLASH (read-only, executable)
    MPU_RNR = 0;
    // FLASH base address
    MPU_RBAR = 0x00000000;  
    MPU_RASR = (0x6 << 24) |  // AP=110 (Privileged+Unprivileged Read-Only)
               (0x0 << 28) |  // XN=0 (Executable)
               (0x0 << 19) |  // TEX=000 (Normal memory)
               (0x1 << 17) |  // C=1 (Cacheable)
               (0x0 << 16) |  // B=0 (Not bufferable)
               (mpu_size_encode(0x200000) << 1) |  // 2MB
               (1 << 0);      // Enable region

    // Region 1: SRAM0 (read/write, no execute)
    MPU_RNR = 1;
    // SRAM0 base address  
    MPU_RBAR = 0x20400000;  
    MPU_RASR = (0x3 << 24) |  // AP=011 (Full access)
               (0x1 << 28) |  // XN=1 (No execute)
               (0x0 << 19) |  // TEX=000
               (0x1 << 18) |  // Execution denied
               (0x1 << 17) |  // B=1
               (mpu_size_encode(0x40000) << 1) |   // 256KB
               (1 << 0);      // Enable region

    // Region 2: SRAM1 (same as above)
    MPU_RNR = 2;
    // SRAM1 base address
    MPU_RBAR = 0x20440000;  
    MPU_RASR = (0x3 << 24) |  
               (0x1 << 28) |  
               (0x0 << 19) |  
               (0x1 << 17) |  
               (0x1 << 16) |  
               (mpu_size_encode(0x40000) << 1) |   
               (1 << 0);    

    // Region 3: SRAM2 (same as above)
    MPU_RNR = 3;
    // SRAM2 base address
    MPU_RBAR = 0x20480000;  
    MPU_RASR = (0x3 << 24) |  
               (0x1 << 28) | 
               (0x0 << 19) |  
               (0x1 << 17) |  
               (0x1 << 16) |  
               (mpu_size_encode(0x40000) << 1) |   
               (1 << 0);      

    // Region 4: Heap guard page (no access)
    uint32_t guard_page_addr = ((uint32_t)&_heap_top + 0x100) & ~0xFF;
    MPU_RNR = 4;
    MPU_RBAR = guard_page_addr;
    MPU_RASR = (0x0 << 24) |  // AP=000 (No access)
               (0x1 << 28) |  // XN=1 (No execution)
               (0x0 << 19) |  // TEX=000
               (0x0 << 17) |  // C=0 (Not cacheable)
               (0x0 << 16) |  // B=0 (Not bufferable)
               (mpu_size_encode(0x100) << 1) |     // 256B
               (1 << 0);      

    // Region 5: Stack guard page (no access)
    uint32_t stack_guard_addr = ((uint32_t)&__StackLimit - 0x100) & ~0xFF;
    MPU_RNR = 5;
    MPU_RBAR = stack_guard_addr;
    MPU_RASR = (0x0 << 24) |  
               (0x1 << 28) |  
               (0x0 << 19) |  
               (0x0 << 17) |  
               (0x0 << 16) |  
               (mpu_size_encode(0x100) << 1) |     
               (1 << 0);   

    // Region 6: Peripherals (privileged-only, device memory)
    MPU_RNR = 6;
    // Peripheral region base address
    MPU_RBAR = 0x40000000;  
    MPU_RASR = (0x1 << 24) |  // AP=001 (Privileged only)
               (0x1 << 28) |  // XN=1 (No execution)
               (0x2 << 19) |  // TEX=010 (Device memory)
               (0x0 << 17) |  // C=0 (Not cacheable)
               (0x0 << 16) |  // B=0 (Not bufferable)
               (mpu_size_encode(0x20000000) << 1) | // 512MB
               (1 << 0);     

    // Region 7: System control space (privileged-only)
    MPU_RNR = 7;
    // System control space
    MPU_RBAR = 0xE0000000;  
    MPU_RASR = (0x1 << 24) |  
               (0x1 << 28) |  
               (0x2 << 19) |  
               (0x0 << 17) |  
               (0x0 << 16) |  
               (mpu_size_encode(0x20000000) << 1) | 
               (1 << 0);      

    // Enable MPU
    // PRIVDEFENA: Disable default memory map (strict mode)
    MPU_CTRL = (0 << 2) | 
    // HFNMIENA: MPU enabled during hard fault and NMI   
               (1 << 1) |    
    // ENABLE: Enable MPU
               (1 << 0);     

    // Barriers to ensure MPU takes effect
    __asm volatile ("dsb");
    __asm volatile ("isb");

    uart_printf("MPU configuration done. All 8 regions configured.\n");
    
    // Optional: Print MPU status for debugging
    uart_printf("MPU_TYPE: 0x%08lX\n", (unsigned long)MPU_TYPE);
    uart_printf("MPU_CTRL: 0x%08lX\n", (unsigned long)MPU_CTRL);
}