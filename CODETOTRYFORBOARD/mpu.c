#include <stdint.h>
#include "uart.h"

// MPU registers
#define MPU_TYPE    (*((volatile uint32_t*)0xE000ED90))
#define MPU_CTRL    (*((volatile uint32_t*)0xE000ED94))
#define MPU_RNR     (*((volatile uint32_t*)0xE000ED98))
#define MPU_RBAR    (*((volatile uint32_t*)0xE000ED9C))
#define MPU_RASR    (*((volatile uint32_t*)0xE000EDA0))

// System Control Block registers
#define SCB_SHCSR   (*((volatile uint32_t*)0xE000ED24))

// Memory regions from linker script
extern uint32_t _sbss, _ebss;      // BSS region boundaries
extern uint32_t __StackLimit;      // Bottom of stack
extern uint32_t __StackTop;        // Top of stack
extern uint32_t _heap_bottom;      // Bottom of heap
extern uint32_t _heap_top;         // Top of heap

void mpu_init(void) {
    uart_printf("Configuring MPU...\n");

    // Disable MPU first
    MPU_CTRL = 0;
    
    // Make sure memory management faults are enabled
    SCB_SHCSR |= (1 << 16);  // Set bit 16 to enable MemManage exceptions
    
    // Memory barriers to ensure changes take effect
    __asm volatile ("dsb");
    __asm volatile ("isb");

    // Region 0: FLASH - RWX for privileged, RX for unprivileged
    MPU_RNR = 0;
    MPU_RBAR = 0x00000000;  // FLASH base address
    MPU_RASR = (0x6 << 24) |  // AP=0b110: RO for both privileged and unprivileged
               (0x0 << 28) |  // XN=0: Execute allowed
               (0x1 << 18) |  // TEX=0b001
               (0x1 << 17) |  // C=1: Cacheable
               (0x1 << 16) |  // B=1: Bufferable  
               (0x14 << 1) |  // SIZE=0x14: 2MB region
               (1 << 0);      // ENABLE=1: Region enabled

    // Region 1: SRAM0 - Full access (stack and data)
    MPU_RNR = 1;
    MPU_RBAR = 0x20400000;  // SRAM0 base address
    MPU_RASR = (0x3 << 24) |  // AP=0b011: Full access
               (0x1 << 28) |  // XN=1: No execution (data region)
               (0x1 << 18) |  // TEX=0b001
               (0x1 << 17) |  // C=1: Cacheable
               (0x1 << 16) |  // B=1: Bufferable
               (0x11 << 1) |  // SIZE=0x11: 256KB region
               (1 << 0);      // ENABLE=1: Region enabled

    // Region 2: SRAM1 - Normal access (BSS section)
    MPU_RNR = 2;
    MPU_RBAR = 0x20440000;  // SRAM1 base address
    MPU_RASR = (0x3 << 24) |  // AP=0b011: Full access
               (0x1 << 28) |  // XN=1: No execution
               (0x1 << 18) |  // TEX=0b001
               (0x1 << 17) |  // C=1: Cacheable
               (0x1 << 16) |  // B=1: Bufferable
               (0x11 << 1) |  // SIZE=0x11: 256KB region
               (1 << 0);      // ENABLE=1: Region enabled

    // Region 3: SRAM2 - Heap region with guard page at the end
    MPU_RNR = 3;
    MPU_RBAR = 0x20480000;  // SRAM2 base address
    MPU_RASR = (0x3 << 24) |  // AP=0b011: Full access
               (0x1 << 28) |  // XN=1: No execution
               (0x1 << 18) |  // TEX=0b001
               (0x1 << 17) |  // C=1: Cacheable
               (0x1 << 16) |  // B=1: Bufferable
               (0x11 << 1) |  // SIZE=0x11: 256KB region
               (1 << 0);      // ENABLE=1: Region enabled

    // Region 4: Heap Guard Page - No access (for detecting heap overflow)
    // Note: Calculate this based on heap top + some small offset
    uint32_t guard_page_addr = ((uint32_t)&_heap_top + 0x100) & ~0xFF;  // Align to 256 bytes
    MPU_RNR = 4;
    MPU_RBAR = guard_page_addr;
    MPU_RASR = (0x0 << 24) |  // AP=0b000: No access
               (0x1 << 28) |  // XN=1: No execution
               (0x0 << 18) |  // TEX=0, C=0, B=0: Strongly ordered
               (0x0 << 17) |
               (0x0 << 16) |
               (0x7 << 1)  |  // SIZE=0x7: 256 bytes (small guard page)
               (1 << 0);      // ENABLE=1: Region enabled

    // Region 5: Stack Guard Region - No access (for detecting stack overflow)
    uint32_t stack_guard_addr = ((uint32_t)&__StackLimit - 0x100) & ~0xFF;  // Align to 256 bytes
    MPU_RNR = 5;
    MPU_RBAR = stack_guard_addr;
    MPU_RASR = (0x0 << 24) |  // AP=0b000: No access
               (0x1 << 28) |  // XN=1: No execution
               (0x0 << 18) |  // TEX=0, C=0, B=0: Strongly ordered
               (0x0 << 17) |
               (0x0 << 16) |
               (0x7 << 1)  |  // SIZE=0x7: 256 bytes (small guard region)
               (1 << 0);      // ENABLE=1: Region enabled
    
    // Region 6: Peripherals - Privileged access only
    MPU_RNR = 6;
    MPU_RBAR = 0x40000000;  // Peripheral region base address
    MPU_RASR = (0x1 << 24) |  // AP=0b001: Privileged access only
               (0x1 << 28) |  // XN=1: No execution
               (0x0 << 19) |  // TEX=0, C=0, B=1: Device memory
               (0x0 << 17) |
               (0x1 << 16) |
               (0x1D << 1) |  // SIZE=0x1D: 512MB region
               (1 << 0);      // ENABLE=1: Region enabled

    // Enable MPU with default memory map as backup
    MPU_CTRL = (1 << 2) |    // PRIVDEFENA: Enable default memory map for privileged software
               (0 << 1) |    // HFNMIENA: MPU is disabled during hard fault and NMI
               (1 << 0);     // ENABLE: Enable MPU

    // Memory barriers to ensure MPU settings take effect
    __asm volatile ("dsb");
    __asm volatile ("isb");

    uart_printf("MPU configuration done. Regions configured: 7\n");
}