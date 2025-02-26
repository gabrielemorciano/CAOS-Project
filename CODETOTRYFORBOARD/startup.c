/*
 * Startup file semplificato senza gestione di heap e stack.
 * Questo file gestisce l'inizializzazione della tabella dei vettori di interruzione
 * e definisce gestori di eccezioni di base, come Reset, Default e HardFault.
 * Non viene gestita la configurazione di heap e stack, che può essere gestita in un file separato.
 */

#include <stdint.h>  /* Include la libreria per il tipo uint32_t, utilizzato per i puntatori e gli indirizzi */

extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss;

/* Exception handlers. */
static void HardFault_Handler(void) __attribute__((naked));  /* Dichiarazione di HardFault_Handler come funzione nuda (senza frame di stack) */
static void Default_Handler(void) __attribute__((naked));   /* Dichiarazione di Default_Handler come funzione nuda */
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
    ( uint32_t * ) &Default_Handler,        // MemManage Handler
    ( uint32_t * ) &Default_Handler,        // BusFault Handler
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
    main();  /* Una volta che il reset è stato eseguito, si avvia l'esecuzione del programma principale */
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
void HardFault_Handler(void)
{
    while (1)
    {
        /* Questo gestore viene chiamato quando si verifica un HardFault (errore irreversibile).
           Come nel Default_Handler, rimane in un ciclo infinito per il debug.
           Potrebbe essere utile eseguire operazioni di debug, come il dumping di registri,
           per analizzare la causa dell'errore. */
    }
}
