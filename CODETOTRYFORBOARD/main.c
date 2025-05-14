#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include "uart.h"
#include "mpu.h"
#include "dma.h"
#define mainTASK_PRIORITY ( tskIDLE_PRIORITY + 2)

extern uint32_t _heap_top;

uint32_t src_buffer[8] = { 1, 2, 3, 4 , 5, 6, 7, 8 };
uint32_t dst_buffer[8] = { 0 };

void vTask1(void *pvParameters) {
    (void) pvParameters;

    // First, run your normal DMA test
    dma_test_transfer();
    
    // Check DMA transfer (printing destination buffer)
    uart_printf("DMA transfer complete.\n");
    for (int i = 0; i < 8; i++) {
        uart_printf("dst_buffer[%d] = %d\n", i, dst_buffer[i]);
    }
    
    // Now test MPU protection for stack guard region
    uart_printf("\nTesting MPU protection:\n");

    // Try to write to heap guard page (should trigger MPU fault)
    uart_printf("1. Attempting to access heap guard page...\n");
    uint32_t *heap_guard = (uint32_t *)((uint32_t)&_heap_top + 0x100);
    uart_printf("   Address to access: 0x%08X\n", (uint32_t)heap_guard);
    
    // This will trigger an MPU fault and jump to the fault handler
    *heap_guard = 0xDEADBEEF;
    
    vTaskDelete(NULL);
}
int main(void) {
    
    uart_init(115200);
    xTaskCreate(vTask1, "Task1", configMINIMAL_STACK_SIZE, NULL, mainTASK_PRIORITY, NULL);
    
    vTaskStartScheduler();

    // Infinite loop (should never reach here if scheduler starts successfully)
    while (1);

    return 0;  
}