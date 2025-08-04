#include <stdint.h>  
#include "uart.h"
#include "mpu.h"

#define SCB_VTOR (*(volatile uint32_t*)0xE000ED08)  // Vector Table Offset Register
extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _heap_top,__StackLimit;

// Exception handlers
static void HardFault_Handler(void) __attribute__((naked));  // Naked function: implemented without compiler-generated prologue/epilogue
static void Default_Handler(void) __attribute__((naked));   // Default catch-all handler
static void MemManage_Handler(void) __attribute__((naked)); // Memory Management Fault handler
void Reset_Handler(void);  // Main system reset handler


// FreeRTOS interrupt handlers
extern void xPortPendSVHandler( void ); // PendSV handler for context switching
extern void xPortSysTickHandler( void );    // SysTick handler for system ticks
extern void vPortSVCHandler( void );    // SVC handler for supervisor calls


extern int main(void);   // Application entry point


extern uint32_t _estack; // Top of the stack (initial SP value)

// Interrupt Vector Table placed in the .isr_vector section and marked as used to avoid linker removal
const uint32_t* isr_vector[] __attribute__((section(".isr_vector"), used)) =
{
    ( uint32_t * ) &_estack,                // Stack pointer
    ( uint32_t * ) &Reset_Handler,          // Reset Handler
    ( uint32_t * ) &Default_Handler,        // NMI Handler
    ( uint32_t * ) &HardFault_Handler,      // HardFault Handler
    ( uint32_t * ) &MemManage_Handler,      // MemManage Handler
    ( uint32_t * ) &Default_Handler,        // BusFault Handlercle
    ( uint32_t * ) &Default_Handler,        // UsageFault Handler
    0,                                      // Reserved
    0,                                      // Reserved
    0,                                      // Reserved
    0,                                      // Reserved
    ( uint32_t * ) &vPortSVCHandler,        // SVC Handler (FreeRTOS)
    ( uint32_t * ) &Default_Handler,        // DebugMon Handler
    0,                                      // Reserved
    ( uint32_t * ) &xPortPendSVHandler,     // PendSV Handler (FreeRTOS)
    ( uint32_t * ) &xPortSysTickHandler,    // SysTick Handler (FreeRTOS)
    // Add your hardware-specific interrupt handlers here
    0,                                      // Placeholder for interrupt 0
    0,                                      // Placeholder for interrupt 1
    0,                                      // Placeholder for interrupt 2
    0,                                      // Placeholder for interrupt 3
};

   // System reset handler: runs after MCU reset
   void Reset_Handler(void)
   {
       // Set the Vector Table Offset Register to point to the vector table
       SCB_VTOR = (uint32_t)&isr_vector;
       uart_printf("isr_vector address: %x\n", &isr_vector);
       
       // Confirm VTOR value
       uart_printf("SCB_VTOR = %x\n", SCB_VTOR);
       
       // Copy initialized data from Flash (_sidata) to SRAM (_sdata to _edata)
       uint32_t *src = &_sidata;
       uint32_t *dst = &_sdata;
       while (dst < &_edata)
       {
           *dst++ = *src++;
       }
   
       // Zero-initialize the .bss section
       dst = &_sbss;
       while (dst < &_ebss)
       {
           *dst++ = 0;
       }
       
       // Initialize Memory Protection Unit
       mpu_init();

       main();
   }

// Default handler: enters infinite loop on unhandled exceptions
void Default_Handler(void)
{
    while (1)
    {
        // Execution is halted here for unhandled exceptions
    }
}

// HardFault handler: prints diagnostic info and halts
void HardFault_Handler(void) {
    volatile uint32_t hfsr = *((volatile uint32_t*)0xE000ED2C); // Hard Fault Status Register
    volatile uint32_t cfsr = *((volatile uint32_t*)0xE000ED28); // Configurable Fault Status Register
    volatile uint32_t mmfsr = cfsr & 0xFF;             // Memory Management Fault Status
    volatile uint32_t bfsr = (cfsr >> 8) & 0xFF;       // Bus Fault Status
    volatile uint32_t ufsr = (cfsr >> 16) & 0xFFFF;    // Usage Fault Status
    volatile uint32_t mmfar = *((volatile uint32_t*)0xE000ED34); // MM Fault Address Register
    
    uart_printf("HardFault occurred!\n");
    uart_printf("HFSR=0x%08X (Hard Fault Status)\n", hfsr);
    uart_printf("CFSR=0x%08X (Configurable Fault Status)\n", cfsr);
    
    if (cfsr & 0xFF) {
        uart_printf("MMFSR=0x%02X (Memory Management Fault Status)\n", mmfsr);
        if (mmfsr & (1 << 7)) { // MMARVALID
            uart_printf("MMFAR=0x%08X (Fault Address)\n", mmfar);
        }
    }
    
    if ((cfsr >> 8) & 0xFF) {
        uart_printf("BFSR=0x%02X (Bus Fault Status)\n", bfsr);
    }
    
    if ((cfsr >> 16) & 0xFFFF) {
        uart_printf("UFSR=0x%04X (Usage Fault Status)\n", ufsr);
    }
    
    // Check if the HardFault was caused by a vector table read fault
    if (hfsr & (1 << 1)) {
        uart_printf("Vector table read fault!\n");
    }
    
    while (1);
}

// Memory Management Fault handler
void MemManage_Handler(void)
{
    volatile uint32_t mmfsr = *((volatile uint32_t*)0xE000ED28) & 0xFF; // Memory Management Fault Status Register
    volatile uint32_t mmfar = *((volatile uint32_t*)0xE000ED34);        // Memory Management Fault Address Register
    
    uart_printf("\n*** MemManage fault detected! ***\n");
    uart_printf("MMFSR=0x%02X\n", mmfsr);
    
    if (mmfsr & (1 << 7)) { // MMARVALID bit
        uart_printf("Fault address: 0x%08X\n", mmfar);
        
        // Analyze the fault address
        if (mmfar > (uint32_t)&_heap_top && mmfar < (uint32_t)&_heap_top + 0x200) {
            uart_printf("Heap overflow detected!\n");
        } else if (mmfar < (uint32_t)&__StackLimit) {
            uart_printf("Stack overflow detected!\n");
        } else {
            uart_printf("General memory protection violation.\n");
        }
    }
    
    if (mmfsr & (1 << 0)) { // Instruction access violation
        uart_printf("Instruction access violation\n");
    }
    
    if (mmfsr & (1 << 1)) { // Data access violation
        uart_printf("Data access violation\n");
    }
    
    // For demonstration purposes, we'll just stop here
    uart_printf("*** System halted ***\n");
    while (1);
}
