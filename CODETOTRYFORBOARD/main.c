#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
//#include "uart.h"

#define mainTASK_PRIORITY ( tskIDLE_PRIORITY + 2)


void vTask1(void *pvParameters) {
    (void) pvParameters;
    //UART_printf("Task1 starting\n");
    __asm__ volatile(
        "mov r0, #0          \n"  // Inizializza R0 a 0
        "mov r1, #10          \n"  // Inizializza R1 a 0
        "loop_start:         \n"  // Etichetta interna
        "add r0, r0, #1      \n"  // Incrementa R0
        "sub r1, r1, #1      \n"  // Decrementa R1
        "cmp r0, #10         \n"  // Confronta con 10
        "blt loop_start      \n"  // Se R0 < 10, torna a loop_start
    );
    //UART_printf("Task1 finished\n");
    
    while (1);  // Quando esce dal loop assembly, blocca il task
}
int main(void) {
    
    //UART_init();
    xTaskCreate(vTask1, "Task1", configMINIMAL_STACK_SIZE, NULL, mainTASK_PRIORITY, NULL);
    
    vTaskStartScheduler();

    // Infinite loop (should never reach here if scheduler starts successfully)
    while (1);

    return 0;  
}