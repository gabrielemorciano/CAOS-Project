#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include "uart.h"
#include "dma.h"
#define mainTASK_PRIORITY ( tskIDLE_PRIORITY + 2)

uint32_t src_buffer[8] = { 1, 2, 3, 4 , 5, 6, 7, 8 };
uint32_t dst_buffer[8] = { 0 };

void vTask1(void *pvParameters) {
    (void) pvParameters;
    uart_printf("ciao\n");
    uart_printf("Task1 suca gabri\n");

    dma_test_transfer();
    
    // Check DMA transfer (printing destination buffer)
    uart_printf("DMA transfer complete. Checking dst_buffer:\n");
    for (int i = 0; i < 8; i++) {
        uart_printf("dst_buffer[%d] = %d\n", i, dst_buffer[i]);
    }
    
    vTaskDelete(NULL);  // Quando esce dal loop assembly, blocca il task
}
int main(void) {
    
    uart_init(115200);
    xTaskCreate(vTask1, "Task1", configMINIMAL_STACK_SIZE, NULL, mainTASK_PRIORITY, NULL);
    
    vTaskStartScheduler();

    // Infinite loop (should never reach here if scheduler starts successfully)
    while (1);

    return 0;  
}