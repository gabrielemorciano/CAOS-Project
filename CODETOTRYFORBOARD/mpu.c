#include <stdint.h>
#include "uart.h"

// MPU registers - Corrected addresses
#define MPU_TYPE    (*((volatile uint32_t*)0xE000ED90))
#define MPU_CTRL    (*((volatile uint32_t*)0xE000ED94))
#define MPU_RNR     (*((volatile uint32_t*)0xE000ED98))
#define MPU_RBAR    (*((volatile uint32_t*)0xE000ED9C))
#define MPU_RASR    (*((volatile uint32_t*)0xE000EDA0))

// System Control Block registers
#define SCB_SHCSR   (*((volatile uint32_t*)0xE000ED24))

// Memory regions from linker script
extern uint32_t _sbss, _ebss;
extern uint32_t __StackLimit;
extern uint32_t __StackTop;
extern uint32_t _heap_bottom;
extern uint32_t _heap_top;

// Helper function to calculate region size encoding
static uint32_t mpu_size_encode(uint32_t size) {
    // MPU size encoding: 2^(SIZE+1) bytes
    // Find the power of 2 that equals size
    uint32_t power = 0;
    uint32_t temp = size >> 1;
    while (temp > 0) {
        power++;
        temp >>= 1;
    }
    return power - 1;  // SIZE field = power - 1
}

void mpu_init(void) {
    uart_printf("Configuring MPU...\n");

    // Disable MPU first
    MPU_CTRL = 0;
    
    // Make sure memory management faults are enabled
    SCB_SHCSR |= (1 << 16);  // Set bit 16 to enable MemManage exceptions
    
    // Memory barriers to ensure changes take effect
    __asm volatile ("dsb");
    __asm volatile ("isb");

    // Region 0: FLASH - Read-only for both privileged and unprivileged
    MPU_RNR = 0;
    MPU_RBAR = 0x00000000;  // FLASH base address
    MPU_RASR = (0x6 << 24) |  // AP=0b110: RO for both privileged and unprivileged
               (0x0 << 28) |  // XN=0: Execute allowed
               (0x0 << 19) |  // TEX=0b000
               (0x1 << 17) |  // C=1: Cacheable
               (0x0 << 16) |  // B=0: Not bufferable for code
               (mpu_size_encode(0x200000) << 1) |  // SIZE: 2MB region (0x13)
               (1 << 0);      // ENABLE=1: Region enabled

    // Region 1: SRAM0 - Full read-write access
    MPU_RNR = 1;
    MPU_RBAR = 0x20400000;  // SRAM0 base address  
    MPU_RASR = (0x3 << 24) |  // AP=0b011: Full access
               (0x1 << 28) |  // XN=1: No execution (data region)
               (0x0 << 19) |  // TEX=0b000
               (0x1 << 17) |  // C=1: Cacheable
               (0x1 << 16) |  // B=1: Bufferable
               (mpu_size_encode(0x40000) << 1) |   // SIZE: 256KB region (0x11)
               (1 << 0);      // ENABLE=1: Region enabled

    // Region 2: SRAM1 - Full read-write access
    MPU_RNR = 2;
    MPU_RBAR = 0x20440000;  // SRAM1 base address
    MPU_RASR = (0x3 << 24) |  // AP=0b011: Full access
               (0x1 << 28) |  // XN=1: No execution
               (0x0 << 19) |  // TEX=0b000
               (0x1 << 17) |  // C=1: Cacheable
               (0x1 << 16) |  // B=1: Bufferable
               (mpu_size_encode(0x40000) << 1) |   // SIZE: 256KB region (0x11)
               (1 << 0);      // ENABLE=1: Region enabled

    // Region 3: SRAM2 - Full read-write access
    MPU_RNR = 3;
    MPU_RBAR = 0x20480000;  // SRAM2 base address
    MPU_RASR = (0x3 << 24) |  // AP=0b011: Full access
               (0x1 << 28) |  // XN=1: No execution
               (0x0 << 19) |  // TEX=0b000
               (0x1 << 17) |  // C=1: Cacheable
               (0x1 << 16) |  // B=1: Bufferable
               (mpu_size_encode(0x40000) << 1) |   // SIZE: 256KB region (0x11)
               (1 << 0);      // ENABLE=1: Region enabled

    // Region 4: Heap Guard Page - No access
    uint32_t guard_page_addr = ((uint32_t)&_heap_top + 0x100) & ~0xFF;
    MPU_RNR = 4;
    MPU_RBAR = guard_page_addr;
    MPU_RASR = (0x0 << 24) |  // AP=0b000: No access
               (0x1 << 28) |  // XN=1: No execution
               (0x0 << 19) |  // TEX=0b000
               (0x0 << 17) |  // C=0: Not cacheable
               (0x0 << 16) |  // B=0: Not bufferable
               (mpu_size_encode(0x100) << 1) |     // SIZE: 256 bytes (0x7)
               (1 << 0);      // ENABLE=1: Region enabled

    // Region 5: Stack Guard Region - No access
    uint32_t stack_guard_addr = ((uint32_t)&__StackLimit - 0x100) & ~0xFF;
    MPU_RNR = 5;
    MPU_RBAR = stack_guard_addr;
    MPU_RASR = (0x0 << 24) |  // AP=0b000: No access
               (0x1 << 28) |  // XN=1: No execution
               (0x0 << 19) |  // TEX=0b000
               (0x0 << 17) |  // C=0: Not cacheable
               (0x0 << 16) |  // B=0: Not bufferable
               (mpu_size_encode(0x100) << 1) |     // SIZE: 256 bytes (0x7)
               (1 << 0);      // ENABLE=1: Region enabled

    // Region 6: Peripherals - Device memory, privileged access only
    MPU_RNR = 6;
    MPU_RBAR = 0x40000000;  // Peripheral region base address
    MPU_RASR = (0x1 << 24) |  // AP=0b001: Privileged access only
               (0x1 << 28) |  // XN=1: No execution
               (0x2 << 19) |  // TEX=0b010: Device memory
               (0x0 << 17) |  // C=0: Not cacheable
               (0x0 << 16) |  // B=0: Not bufferable
               (mpu_size_encode(0x20000000) << 1) | // SIZE: 512MB region (0x1C)
               (1 << 0);      // ENABLE=1: Region enabled

    // Region 7: System Control Space - Device memory, privileged only
    MPU_RNR = 7;
    MPU_RBAR = 0xE0000000;  // System control space
    MPU_RASR = (0x1 << 24) |  // AP=0b001: Privileged access only
               (0x1 << 28) |  // XN=1: No execution
               (0x2 << 19) |  // TEX=0b010: Device memory
               (0x0 << 17) |  // C=0: Not cacheable
               (0x0 << 16) |  // B=0: Not bufferable
               (mpu_size_encode(0x20000000) << 1) | // SIZE: 512MB region (0x1C)
               (1 << 0);      // ENABLE=1: Region enabled

    // Enable MPU with background region disabled for strict control
    MPU_CTRL = (0 << 2) |    // PRIVDEFENA: Disable default memory map (strict mode)
               (1 << 1) |    // HFNMIENA: MPU enabled during hard fault and NMI
               (1 << 0);     // ENABLE: Enable MPU

    // Memory barriers to ensure MPU settings take effect
    __asm volatile ("dsb");
    __asm volatile ("isb");

    uart_printf("MPU configuration done. All 8 regions configured.\n");
    
    // Optional: Print MPU status for debugging
    uart_printf("MPU_TYPE: 0x%08lX\n", (unsigned long)MPU_TYPE);
    uart_printf("MPU_CTRL: 0x%08lX\n", (unsigned long)MPU_CTRL);
}