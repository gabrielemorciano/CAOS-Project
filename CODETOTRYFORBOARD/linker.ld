MEMORY
{
    FLASH (xr) : ORIGIN = 0x00000000, LENGTH = 2M /* Memoria FLASH, accessibile in lettura (r) e scrittura (x), con inizio a 0x00000000 e lunghezza 2MB */
    
    SRAM0 (rw) : ORIGIN = 0x20400000, LENGTH = 256K /* Prima regione di SRAM, accessibile in lettura e scrittura (rw), con inizio a 0x20400000 e lunghezza 256KB */
    SRAM1 (rw) : ORIGIN = 0x20440000, LENGTH = 256K /* Seconda regione di SRAM, accessibile in lettura e scrittura (rw), con inizio a 0x20440000 e lunghezza 256KB */
    SRAM2 (rw) : ORIGIN = 0x20480000, LENGTH = 256K /* Terza regione di SRAM, accessibile in lettura e scrittura (rw), con inizio a 0x20480000 e lunghezza 256KB */
}

ENTRY(Reset_Handler)  /* Indica la funzione di ingresso (di reset) per l'inizio dell'esecuzione del programma */

_estack = ORIGIN(SRAM0) + LENGTH(SRAM0); /* Definisce l'indirizzo di inizio dello stack (fine della memoria SRAM0) */

_Min_Heap_Size = 0x8000;  /* 32KB for the heap size */
_Min_Stack_Size = 0x4000; /* 16KB stack for each task */

SECTIONS
{
    /* Sezione della vector table degli interrupt */
    .isr_vector :
    {
        __vector_table = .;  /* Posiziona la variabile __vector_table alla posizione corrente */
        KEEP(*(.isr_vector))  /* Mantieni (non rimuovere) tutto il contenuto della sezione .isr_vector */
        . = ALIGN(4);          /* Allinea la sezione alla dimensione di 4 byte */
    } > FLASH                  /* La sezione viene messa in FLASH */

    /* Sezione del codice (testo) e delle costanti */
    .text :
    {
        *(.text)              /* Include tutte le sezioni .text */
        *(.rodata*)           /* Include tutte le sezioni di sola lettura, come .rodata (dati costanti) */
        *(.constdata*)        /* Include tutte le sezioni di dati costanti */
        _etext = .;           /* La variabile _etext rappresenta la fine della sezione .text */
        _sidata = .;          /* La variabile _sidata rappresenta l'inizio della sezione di dati iniziali */
    } > FLASH                  /* La sezione viene messa in FLASH */

    /* Sezione dei dati (variabili globali inizializzate) */
    .data :
    {
        . = ALIGN(8);         /* Allinea la sezione a 8 byte */
        _data = .;            /* La variabile _data rappresenta l'inizio della sezione .data */
        _sdata = .;           /* La variabile _sdata rappresenta l'inizio della sezione dati iniziali */
        *(vtable)             /* Include la tabella delle funzioni virtuali, se presente */
        *(.data)              /* Include tutte le sezioni .data (variabili inizializzate) */
        _edata = .;           /* La variabile _edata rappresenta la fine della sezione .data */
    } > SRAM0                 /* La sezione viene messa in SRAM0 */

    /* Sezione delle variabili non inizializzate (BSS) */
    .bss :
    {
        . = ALIGN(8);         /* Allinea la sezione a 8 byte */
        _bss = .;             /* La variabile _bss rappresenta l'inizio della sezione .bss */
        _sbss = .;            /* La variabile _sbss rappresenta l'inizio della sezione bss iniziali */
        *(.bss)               /* Include tutte le sezioni .bss (variabili non inizializzate) */
        _ebss = .;            /* La variabile _ebss rappresenta la fine della sezione .bss */
        PROVIDE(end = .);     /* La variabile end viene utilizzata per indicare la fine della sezione .bss */
    } > SRAM1                 /* La sezione viene messa in SRAM1 */

    /* Heap Section */
    .heap :
    {
        . = ALIGN(8);
        PROVIDE (_heap_bottom = .);   /* Mark the start of the heap */
        . = . + _Min_Heap_Size;        /* Add the heap size */
        PROVIDE (_heap_top = .);       /* Mark the end of the heap */
    } > SRAM2

    /* Spazio aggiuntivo che può essere utilizzato in SRAM2 */
    .extra_data :
    {
        . = ALIGN(8);         /* Allinea la sezione a 8 byte */
        *(.extra_data)        /* Include tutte le sezioni .extra_data (sezione opzionale per dati extra) */
        . = ALIGN(8);         /* Riallinea alla fine della sezione */
    } > SRAM2                 /* La sezione viene messa in SRAM2 */
    
    /* Stack */
    __StackTop = ORIGIN(SRAM0) + LENGTH(SRAM0);
    __StackLimit = __StackTop - _Min_Stack_Size;
    PROVIDE(__stack = __StackTop);

    /* Check if data + heap + stack exceeds RAM limit */
    /*ASSERT(__StackLimit >= _heap_top, "region RAM overflowed with stack and heap")*/
    ASSERT(__StackLimit >= ORIGIN(SRAM0), "Stack overflows SRAM0")
    ASSERT(_heap_top <= ORIGIN(SRAM2) + LENGTH(SRAM2), "Heap overflows SRAM2")
}
