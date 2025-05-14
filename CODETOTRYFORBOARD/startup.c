/*
 * Startup file semplificato senza gestione di heap e stack.
 * Questo file gestisce l'inizializzazione della tabella dei vettori di interruzione
 * e definisce gestori di eccezioni di base, come Reset, Default e HardFault.
 * Non viene gestita la configurazione di heap e stack, che può essere gestita in un file separato.
 */

#include <stdint.h>  /* Include la libreria per il tipo uint32_t, utilizzato per i puntatori e gli indirizzi */
#include "uart.h"
#include "mpu.h"

#define SCB_VTOR (*(volatile uint32_t*)0xE000ED08)
extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _heap_top,__StackLimit;

/* Exception handlers. */
static void HardFault_Handler(void) __attribute__((naked));  /* Dichiarazione di HardFault_Handler come funzione nuda (senza frame di stack) */
static void Default_Handler(void) __attribute__((naked));   /* Dichiarazione di Default_Handler come funzione nuda */
static void MemManage_Handler(void) __attribute__((naked));     /* Dichiarazione di Reset_Handler come funzione nuda */
void Reset_Handler(void);  /* Dichiarazione di Reset_Handler che avvia l'esecuzione del programma */


/* FreeRTOS interrupt handlers. */
extern void xPortPendSVHandler( void );
extern void xPortSysTickHandler( void );
extern void vPortSVCHandler( void );
/* Dichiarazione del punto di ingresso del programma. */
extern int main(void);  /* La funzione main() è dichiarata esternamente e sarà il punto di ingresso del programma */

/* Tabella dei vettori delle interruzioni (Interrupt Vector Table - IVT).
   Questa tabella contiene gli indirizzi di memoria dei gestori delle eccezioni
   e degli interrupt. Ogni voce è un puntatore alla funzione che deve essere eseguita
   quando si verifica una determinata interruzione o eccezione. */
extern uint32_t _estack; /* Fine della memoria SRAM, utilizzato come puntatore allo stack iniziale */

/* Definizione della tabella dei vettori, posizionata nella sezione ".isr_vector" del linker.
   L'attributo `used` impedisce al linker di rimuoverla durante la fase di ottimizzazione,
   anche se non viene utilizzata direttamente nel codice. */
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
    // Additional handlers as needed
};

/* Funzione di reset del sistema. Questo gestore viene chiamato al reset del microcontrollore
   e avvia l'esecuzione del programma chiamando la funzione `main`. */
   void Reset_Handler(void)
   {
       // Set VTOR to point to your vector table
       SCB_VTOR = (uint32_t)&isr_vector;
       uart_printf("isr_vector address: %x\n", &isr_vector);
       
       // Verify VTOR was set correctly
       uart_printf("SCB_VTOR = %x\n", SCB_VTOR);
       
       // Copy .data section from Flash to SRAM
       uint32_t *src = &_sidata;
       uint32_t *dst = &_sdata;
       while (dst < &_edata)
       {
           *dst++ = *src++;
       }
   
       // Zero out .bss section
       dst = &_sbss;
       while (dst < &_ebss)
       {
           *dst++ = 0;
       }
       
       mpu_init();
       main();
   }

/* Funzione di gestione delle eccezioni non gestite. */
void Default_Handler(void)
{
    while (1)
    {
        /* Il ciclo infinito qui dentro è una "trap" che blocca l'esecuzione quando un'eccezione
           non gestita viene sollevata. È utile durante il debug per identificare errori
           o eccezioni non trattate esplicitamente. */
    }
}

/* Gestore per l'errore HardFault. */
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

//Handling MPU violations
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
    
    if (mmfsr & (1 << 0)) { // IACCVIOL
        uart_printf("Instruction access violation\n");
    }
    
    if (mmfsr & (1 << 1)) { // DACCVIOL
        uart_printf("Data access violation\n");
    }
    
    // In a more advanced implementation, you could potentially:
    // 1. Log the fault
    // 2. Attempt recovery for certain types of faults
    // 3. Restart the task or system
    
    // For demonstration purposes, we'll just stop here
    uart_printf("*** System halted ***\n");
    while (1);
}
