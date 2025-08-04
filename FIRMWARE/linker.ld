MEMORY
{
    FLASH (xr) : ORIGIN = 0x00000000, LENGTH = 2M /* Executable and readable flash memory (2MB) */
    SRAM0 (rw) : ORIGIN = 0x20400000, LENGTH = 256K /* Main SRAM region (used for .data, stack top) */
    SRAM1 (rw) : ORIGIN = 0x20440000, LENGTH = 256K /* Secondary SRAM region (used for .bss) */
    SRAM2 (rw) : ORIGIN = 0x20480000, LENGTH = 256K /* Additional SRAM region (used for heap, extra data) */
}
ENTRY(Reset_Handler)  /* Program entry point */

_estack = ORIGIN(SRAM0) + LENGTH(SRAM0); /* Initial stack pointer (top of SRAM0) */

_Min_Heap_Size = 0x8000;  /* Minimum heap size: 32KB */
_Min_Stack_Size = 0x4000; /* Minimum stack size: 16KB */

SECTIONS
{
    .isr_vector :
    {
        __vector_table = .;  /* Address of the interrupt vector table */
        KEEP(*(.isr_vector))  /* Preserve vector table section during linking */
        . = ALIGN(4);          /* Align to 4-byte boundary */
    } > FLASH                 

    .text :
    {
        *(.text)              /* Program code */
        *(.rodata*)           /* Read-only data */
        *(.constdata*)        /* Constant data */
        _etext = .;           /* End of .text section */
        _sidata = .;          /* Start of initialized data in flash */
    } > FLASH                  

    .data :
    {
        . = ALIGN(8);         
        _data = .;            /* Start of .data section */
        _sdata = .;           /* Start of data segment in RAM */
        *(.data)              /* Initialized global/static variables */
        _edata = .;           /* End of .data section */
    } > SRAM0                 

    .bss :
    {
        . = ALIGN(8);         
        _bss = .;             
        _sbss = .;            /* Start of .bss section */
        *(.bss)               /* Uninitialized global/static variables */
        _ebss = .;            /* End of .bss section */
        PROVIDE(end = .);     
    } > SRAM1                 

    .heap :
    {
        . = ALIGN(8);
        PROVIDE (_heap_bottom = .);   /* Start of heap */
        . = . + _Min_Heap_Size;       /* Add the heap size */
        PROVIDE (_heap_top = .);      /* Mark the end of the heap */
    } > SRAM2

    .extra_data :
    {
        . = ALIGN(8);         
        *(.extra_data)        /* Optional section for additional user data */
        . = ALIGN(8);         
    } > SRAM2                 
    
    /* Stack */
    __StackTop = ORIGIN(SRAM0) + LENGTH(SRAM0);
    __StackLimit = __StackTop - _Min_Stack_Size;
    PROVIDE(__stack = __StackTop);

    /* Check if data + heap + stack exceeds RAM limit */
    /*ASSERT(__StackLimit >= _heap_top, "region RAM overflowed with stack and heap")*/
    ASSERT(__StackLimit >= ORIGIN(SRAM0), "Stack overflows SRAM0")
    ASSERT(_heap_top <= ORIGIN(SRAM2) + LENGTH(SRAM2), "Heap overflows SRAM2")
}
