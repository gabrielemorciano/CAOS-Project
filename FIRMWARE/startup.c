#include <stdint.h>  
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "uart.h"
#include "mpu.h"
#include "dma.h"

// Vector Table Offset Register
#define SCB_VTOR (*(volatile uint32_t*)0xE000ED08)  

extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _heap_top,__StackLimit;
extern volatile uint32_t dma_interrupt_count[3];
extern volatile uint32_t uart_interrupt_count;

// Exception handlers
// Naked function: implemented without compiler-generated prologue/epilogue
static void HardFault_Handler(void) __attribute__((naked)); 
// Default catch-all handler 
static void Default_Handler(void) __attribute__((naked));   
// Memory Management Fault handler
static void MemManage_Handler(void) __attribute__((naked)); 
// Main system reset handler
void Reset_Handler(void);  

// Interrupt handler prototypes
void DMA_Channel0_IRQHandler(void);
void DMA_Channel1_IRQHandler(void);
void DMA_Channel2_IRQHandler(void);

//void DMA_Channel3_IRQHandler(void);
void LPUART0_IRQHandler(void);

// Gate used to temporarily disable ISR processing
static volatile bool interrupt_handlers_active = true;

// DMA Channel 0 interrupt handler
void DMA_Channel0_IRQHandler(void) {
    // Early exit if handlers are currently disabled
    if (!interrupt_handlers_active) return;
    
    // Increment local interrupt counter for diagnostics
    dma_interrupt_count[0]++;
    
    // Clear the interrupt source immediately
    volatile uint32_t *ch0_csr = (volatile uint32_t *)(EDMA_BASE + 0x100);
    uint32_t current_csr = *ch0_csr;
    
    // If DONE bit is set in CSR
    if (current_csr & (1 << 1)) {  
        // Write 1 to clear DONE bit (write-1-to-clear)
        *ch0_csr = (1 << 1);  
    }
    
    // Disable this interrupt temporarily if it fires too often
    if (dma_interrupt_count[0] > 100) {
        volatile uint32_t *nvic_icer0 = (volatile uint32_t*)0xE000E180;
        // NVIC ICER: disable IRQ for DMA Channel 0
        *nvic_icer0 |= (1 << 4);  
        interrupt_handlers_active = false;
    }
}

// DMA Channel 1 interrupt handler
void DMA_Channel1_IRQHandler(void) {
    if (!interrupt_handlers_active) return;
    
    dma_interrupt_count[1]++;
    
    volatile uint32_t *ch1_csr = (volatile uint32_t *)(EDMA_BASE + 0x100 + 4);
    uint32_t current_csr = *ch1_csr;
    
    // If DONE bit is set
    if (current_csr & (1 << 1)) {  
        // Write 1 to clear DONE bit
        *ch1_csr = (1 << 1); 
        // Notify DMA-TX completion to higher-level driver 
        dma_uart_tx_complete(); 
    }
    
    if (dma_interrupt_count[1] > 100) {
        volatile uint32_t *nvic_icer0 = (volatile uint32_t*)0xE000E180;
        *nvic_icer0 |= (1 << 5);
        interrupt_handlers_active = false;
    }
}

// DMA Channel 2 interrupt handler
void DMA_Channel2_IRQHandler(void) {
    if (!interrupt_handlers_active) return;
    
    dma_interrupt_count[2]++;
    
    volatile uint32_t *ch2_csr = (volatile uint32_t *)(EDMA_BASE + 0x100 + 8);
    uint32_t current_csr = *ch2_csr;
    
    if (current_csr & (1 << 1)) {
        *ch2_csr = (1 << 1);
        dma_uart_rx_complete(); 
    }
    
    if (dma_interrupt_count[2] > 100) {
        volatile uint32_t *nvic_icer0 = (volatile uint32_t*)0xE000E180;
        // Disable DMA Channel 2 IRQ
        *nvic_icer0 |= (1 << 6);
        interrupt_handlers_active = false;
    }
}

// UART interrupt handler
void LPUART0_IRQHandler(void) {
    uart_interrupt_count++;
    
    // Pointers to UART registers: STAT and DATA
    volatile uint32_t *uart_stat = (volatile uint32_t *)(UART_BASE_ADDR + 0x14);
    volatile uint32_t *uart_data = (volatile uint32_t *)(UART_BASE_ADDR + 0x1C);
    
    uint32_t status = *uart_stat;
    
    // RDRF (Receive Data Register Full)
    if (status & (1 << 21)) {  
        // Read data to clear RDRF
        volatile uint32_t received_data = *uart_data;
        (void)received_data;
    }
    
    // TC (Transmission Complete)
    if (status & (1 << 23)) {  
        // Clear TC by writing 1
        *uart_stat |= (1 << 23);
    }
}

// FreeRTOS interrupt handlers
// PendSV handler for context switching
extern void xPortPendSVHandler( void ); 
// SysTick handler for system ticks
extern void xPortSysTickHandler( void );  
// SVC handler for supervisor calls  
extern void vPortSVCHandler( void );    

// Application entry point
extern int main(void);   

// Top of the stack (initial SP value)
extern uint32_t _estack; 

// Interrupt Vector Table placed in the .isr_vector section and marked as used to avoid linker removal
const uint32_t* isr_vector[] __attribute__((section(".isr_vector"), used)) =
{
    ( uint32_t * ) &_estack,                // 0: Stack pointer
    ( uint32_t * ) &Reset_Handler,          // 1: Reset Handler
    ( uint32_t * ) &Default_Handler,        // 2: NMI Handler
    ( uint32_t * ) &HardFault_Handler,      // 3: HardFault Handler
    ( uint32_t * ) &MemManage_Handler,      // 4: MemManage Handler
    ( uint32_t * ) &Default_Handler,        // 5: BusFault Handler
    ( uint32_t * ) &Default_Handler,        // 6: UsageFault Handler
    0,                                      // 7: Reserved
    0,                                      // 8: Reserved
    0,                                      // 9: Reserved
    0,                                      // 10: Reserved
    ( uint32_t * ) &vPortSVCHandler,        // 11: SVC Handler (FreeRTOS)
    ( uint32_t * ) &Default_Handler,        // 12: DebugMon Handler
    0,                                      // 13: Reserved
    ( uint32_t * ) &xPortPendSVHandler,     // 14: PendSV Handler (FreeRTOS)
    ( uint32_t * ) &xPortSysTickHandler,    // 15: SysTick Handler (FreeRTOS)
    
    // External Interrupts (IRQ 0-15)
    ( uint32_t * ) &Default_Handler,        // 16: IRQ 0
    ( uint32_t * ) &Default_Handler,        // 17: IRQ 1
    ( uint32_t * ) &Default_Handler,        // 18: IRQ 2
    ( uint32_t * ) &Default_Handler,        // 19: IRQ 3
    ( uint32_t * ) &DMA_Channel0_IRQHandler,        // 20: IRQ 4 - DMA TCD 0
    ( uint32_t * ) &DMA_Channel1_IRQHandler,        // 21: IRQ 5 - DMA TCD 1
    ( uint32_t * ) &DMA_Channel2_IRQHandler,        // 22: IRQ 6 - DMA TCD 2
    ( uint32_t * ) &Default_Handler,        // 23: IRQ 7 - DMA TCD 3
    ( uint32_t * ) &Default_Handler,        // 24: IRQ 8
    ( uint32_t * ) &Default_Handler,        // 25: IRQ 9
    ( uint32_t * ) &Default_Handler,        // 26: IRQ 10
    ( uint32_t * ) &Default_Handler,        // 27: IRQ 11
    ( uint32_t * ) &Default_Handler,        // 28: IRQ 12
    ( uint32_t * ) &Default_Handler,        // 29: IRQ 13
    ( uint32_t * ) &Default_Handler,        // 30: IRQ 14
    ( uint32_t * ) &Default_Handler,        // 31: IRQ 15
    
    [32 ... 156] = ( uint32_t * ) &Default_Handler,  // IRQ 16-140
    ( uint32_t * ) &LPUART0_IRQHandler,        // 157: IRQ 141 - LPUART0
    [158 ... 175] = ( uint32_t * ) &Default_Handler, 
};

// System reset handler: runs after MCU reset
void Reset_Handler(void)
{
    // Set the Vector Table Offset Register to point to the vector table
    SCB_VTOR = (uint32_t)&isr_vector;
    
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
    
    // Initialize UART BEFORE any uart_printf calls
    uart_init(115200);
    
    uart_printf("=== System Boot ===\n");
    uart_printf("isr_vector address: 0x%08X\n", (uint32_t)&isr_vector);
    uart_printf("SCB_VTOR = 0x%08X\n", SCB_VTOR);
    
    // Initialize Memory Protection Unit
    mpu_init();
    
    // Jump to main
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
    // Read fault status registers for diagnostics
    // Hard Fault Status Register
    volatile uint32_t hfsr = *((volatile uint32_t*)0xE000ED2C);
    // Configurable Fault Status Register
    volatile uint32_t cfsr = *((volatile uint32_t*)0xE000ED28); 
    // Memory Management Fault Status
    volatile uint32_t mmfsr = cfsr & 0xFF;             
    // Bus Fault Status
    volatile uint32_t bfsr = (cfsr >> 8) & 0xFF;       
    // Usage Fault Status
    volatile uint32_t ufsr = (cfsr >> 16) & 0xFFFF;    
    // MM Fault Address Register
    volatile uint32_t mmfar = *((volatile uint32_t*)0xE000ED34); 
    
    uart_printf("HardFault occurred!\n");
    uart_printf("HFSR=0x%08X (Hard Fault Status)\n", hfsr);
    uart_printf("CFSR=0x%08X (Configurable Fault Status)\n", cfsr);
    
    if (cfsr & 0xFF) {
        uart_printf("MMFSR=0x%02X (Memory Management Fault Status)\n", mmfsr);
        if (mmfsr & (1 << 7)) { // MMARVALID: fault address is valid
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
    // Read MMFSR and MMFAR for details
    // Memory Management Fault Status Register
    volatile uint32_t mmfsr = *((volatile uint32_t*)0xE000ED28) & 0xFF; 
    // Memory Management Fault Address Register
    volatile uint32_t mmfar = *((volatile uint32_t*)0xE000ED34);        
    
    uart_printf("\n*** MemManage fault detected! ***\n");
    uart_printf("MMFSR=0x%02X\n", mmfsr);
    
    if (mmfsr & (1 << 7)) { // MMARVALID bit set: fault address is valid
        uart_printf("Fault address: 0x%08X\n", mmfar);
        
        // Analyze the fault address
        if (mmfar > (uint32_t)&_heap_top && mmfar < (uint32_t)&_heap_top + 0x200) {
            // Address in heap guard region
            uart_printf("Heap overflow detected!\n");
        } else if (mmfar < (uint32_t)&__StackLimit) {
            // Address below stack limit indicates overflow
            uart_printf("Stack overflow detected!\n");
        } else {
            uart_printf("General memory protection violation.\n");
        }
    }
    
    // Instruction access violation
    if (mmfsr & (1 << 0)) { 
        uart_printf("Instruction access violation\n");
    }
    
    // Data access violation
    if (mmfsr & (1 << 1)) { 
        uart_printf("Data access violation\n");
    }
    
    // For demonstration purposes, we'll just stop here
    uart_printf("*** System halted ***\n");
    while (1);
}
