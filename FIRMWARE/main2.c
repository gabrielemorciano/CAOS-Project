#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"
#include <stdio.h>
#include <string.h>
#include "uart.h"
#include "mpu.h"
#include "dma.h"


#define mainTASK_PRIORITY 2 

SemaphoreHandle_t xSyncSemaphore;

extern uint32_t *_heap_top;

// Global interrupt counters for testing
volatile uint32_t dma_interrupt_count[4] = {0, 0, 0, 0};
volatile uint32_t uart_interrupt_count = 0;
volatile bool interrupt_test_running = false;

// Initialize buffers with known values
uint32_t src_buffer[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
uint32_t dst_buffer[8] = { 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF,
                           0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF };

 
void configure_dma_interrupts_properly(void) {
    uart_printf("Configuring DMA interrupts properly...\n");

    // First, ensure all DMA channels are in a clean state
    for (int ch = 0; ch < 4; ch++) {
        // Clear any pending interrupt flags in DMA controller
        volatile uint32_t *ch_csr = (volatile uint32_t *)(EDMA_BASE + 0x100 + (ch * 4));
        *ch_csr = (1 << 1);  // Write 1 to clear DONE bit if set
        
        uart_printf("DMA CH%d: Cleared, CSR = 0x%08X\n", ch, *ch_csr);
    }

    // Enable DMA interrupts in NVIC
    volatile uint32_t *nvic_iser0 = (volatile uint32_t*)0xE000E100;
    *nvic_iser0 |= (1 << 4);  // Enable DMA Channel 0 (IRQ 4)
    *nvic_iser0 |= (1 << 5);  // Enable DMA Channel 1 (IRQ 5)
    *nvic_iser0 |= (1 << 6);  // Enable DMA Channel 2 (IRQ 6)
    *nvic_iser0 |= (1 << 7);  // Enable DMA Channel 3 (IRQ 7)

    // Enable global interrupts
    __asm volatile ("cpsie i" : : : "memory");

    uart_printf("DMA interrupts enabled properly.\n");
}

void vTaskMemoryAlignmentTest(void *pvParameters) {
    // Test 1: Memory alignment test
    uart_printf("=== Testing memory alignment ===\n");
    uart_printf("src_buffer address: 0x%08X (aligned: %s)\n", 
               (uint32_t)src_buffer, 
               ((uint32_t)src_buffer % 4 == 0) ? "YES" : "NO");
    uart_printf("dst_buffer address: 0x%08X (aligned: %s)\n", 
               (uint32_t)dst_buffer, 
               ((uint32_t)dst_buffer % 4 == 0) ? "YES" : "NO");
    if (((uint32_t)src_buffer % 4 != 0) || ((uint32_t)dst_buffer % 4 != 0)) {
        uart_printf("ERROR: Buffers not properly aligned. Aborting tests.\n"); //does not continue the test if not aligned properly
        vTaskDelete(NULL);
    }
    xSemaphoreGive(xSyncSemaphore);
    vTaskDelete(NULL);
}
void vTaskMemToMemDMA(void *pvParameters) {
    // Test 2: Memory-to-Memory DMA (uses Channel 0) with debug

    (void) pvParameters;
    size_t num_elements = sizeof(src_buffer) / sizeof(src_buffer[0]); // Dynamic size
    uart_printf("=== Testing Memory-to-Memory DMA transfer ===\n");
    dma_test_transfer();
    // Print pre-transfer debug info
    dma_print_tcd_config(DMA_CHANNEL_MEM2MEM);
    // Check DMA transfer results
    uart_printf("Memory-to-Memory DMA transfer analysis:\n");
    bool transfer_success = true;
    for (size_t i = 0; i < num_elements; i++) {
        uart_printf("dst_buffer[%d] = %d (expected: %d) %s\n", 
                   i, dst_buffer[i], src_buffer[i],
                   (dst_buffer[i] == src_buffer[i]) ? "yes" : "no");
        if (dst_buffer[i] != src_buffer[i]) {
            transfer_success = false;
        }
    }
    uart_printf("Memory-to-Memory transfer: %s\n", transfer_success ? "SUCCESS" : "FAILED");

    // Test 3: Retrying the DMA transfer after register dump

    uart_printf("=== DMA Transfer after register dump ===\n");
    uart_printf("EDMA_BASE: 0x%08X\n", EDMA_BASE);
    uart_printf("TCD_BASE:  0x%08X\n", TCD_BASE);
    for (int ch = 0; ch < 3; ch++) {
        uart_printf("Channel %d CSR: 0x%08X\n", ch, CH_CSR(ch));
    }

    uart_printf("\n8. Second memory-to-memory transfer test...\n");
    
    // Change source data
    for (size_t i = 0; i < num_elements; i++) {
        src_buffer[i] = (i + 1) * 10;  // 10, 20, 30, etc.
    }
    
    // Reset destination
    for (size_t i = 0; i < num_elements; i++) {
        dst_buffer[i] = 0x55555555;
    }
    
    dma_test_transfer();
    xSemaphoreGive(xSyncSemaphore);
    vTaskDelete(NULL);
}
void vTaskUartTxDMA(void *pvParameters) {
    // Test 4: UART DMA transmission (uses Channel 1)
    uart_printf("=== Testing UART transmission using DMA ===\n");
    // Reset the UART TX channel first
    dma_reset_channel(DMA_CHANNEL_UART_TX);

    char dma_uart_buffer[] = "Hello from UART DMA!\n";
    uart_printf("About to send: \"%s\" (%d bytes)\n", dma_uart_buffer, strlen(dma_uart_buffer));
    
    // Print UART TX TCD before transfer
    dma_print_tcd_config(DMA_CHANNEL_UART_TX);
    
    bool dma_started = uart_send_dma((uint8_t *)dma_uart_buffer, strlen(dma_uart_buffer));
    if (dma_started) {
        uart_printf("UART DMA transmission completed successfully.\n");
    } else {
        uart_printf("UART DMA transmission failed to start.\n");
    }
    xSemaphoreGive(xSyncSemaphore);
    vTaskDelete(NULL);
}
void vTaskUartRxDMA(void *pvParameters) {
    // Test 5: UART RX DMA setup
    uart_printf("=== UART reception simulation using DMA ===\n"); 
    uart_printf("Setting up UART RX DMA...\n");
    static uint8_t rx_buffer[16];
    const char test_data[] = "TestRX123";
    const size_t len = strlen(test_data);

    // Initialize buffer with known pattern (0xFF)
    memset(rx_buffer, 0xFF, len);

    uart_printf("Data to transfer: \"%s\" (%u bytes)\n", test_data, (unsigned)len);
    uart_printf("Received: ");

    // Loop to simulate UART data arrival and DMA transfer per byte
    bool all_transfers_ok = true;
    for (size_t i = 0; i < len; i++) {
        
        // 1. Simulate UART receiving a character by writing to UART_DATA_REG
        *(volatile uint32_t *)UART_DATA_REG = (uint32_t)test_data[i];
        
        // 2. Trigger DMA transfer for a single byte into rx_buffer[i]
        dma_uart_rx_single_byte(rx_buffer, i);
    }

    // Final result check
    uart_printf("\nFinal result:\n");
    bool data_match = true;
    for (size_t i = 0; i < len; i++) {
        uint8_t received = rx_buffer[i];
        uint8_t expected = (uint8_t)test_data[i];
        
        uart_printf("rx_buffer[%u] = 0x%02X ('%c') - expected 0x%02X ('%c') %s\n",
                (unsigned)i, received, received, expected, expected,
                (received == expected) ? "yes" : "no");
                
        if (received != expected) {
            data_match = false;
        }
    }

    bool overall_success = all_transfers_ok && data_match;
    uart_printf("\n UART RX DMA Test (optimized): %s\n", 
            overall_success ? " SUCCESS" : " FAILED");

    if (overall_success) {
        uart_printf("All %u bytes were successfully transferred from UART to buffer!\n", (unsigned)len);
        uart_printf("The function dma_uart_rx_single_byte() is working as expected\n");
        xSemaphoreGive(xSyncSemaphore);
        vTaskDelete(NULL);
    } else {
        if (!all_transfers_ok) {
            uart_printf("DMA transfer errors occurred\n");
        }
        if (!data_match) {
            uart_printf("Received data does not match expected values\n");
        }
        vTaskDelete(NULL);
    }

    
}
void vTaskDMAStatusCheck(void *pvParameters) {
    // Test 4: Check DMA channel status (check if any channel is busy or idle)
    //if idle means that the channel is not in use --> all DMA channels have completed their operations
    uart_printf("=== Checking DMA channel status ===\n");
    uart_printf("Mem2Mem: %s\n", dma_is_channel_busy(DMA_CHANNEL_MEM2MEM) ? "BUSY" : "IDLE");
    uart_printf("UART TX: %s\n", dma_is_channel_busy(DMA_CHANNEL_UART_TX) ? "BUSY" : "IDLE");
    uart_printf("UART RX: %s\n", dma_is_channel_busy(DMA_CHANNEL_UART_RX) ? "BUSY" : "IDLE");
    xSemaphoreGive(xSyncSemaphore);
    vTaskDelete(NULL);
}

void vTaskMixedUart(void *pvParameters) {
    // Test 6: Mixed UART usage (normal + DMA)
    uart_printf("=== Testing mixed UART usage ===\n");
    uart_printf("This message uses normal UART (uart_printf).\n");
    char mixed_dma_buffer[] = "This message uses DMA!\n";
    uart_send_dma((uint8_t *)mixed_dma_buffer, strlen(mixed_dma_buffer));
    uart_printf("Back to normal UART after DMA.\n");
    xSemaphoreGive(xSyncSemaphore);
    vTaskDelete(NULL);
}

void vTaskMpuTest(void *pvParameters) {
    // Test 7: MPU protection test
    uart_printf("=== Testing MPU protection ===\n");
    uart_printf("Attempting to access heap guard page...\n");
    uint32_t *heap_guard = (uint32_t *)((uint32_t)&_heap_top + 0x100);
    uart_printf("Address to access: 0x%08X\n", (uint32_t)heap_guard);
    
    // This will trigger an MPU fault and jump to the fault handler
    *heap_guard = 0xDEADBEEF;
    xSemaphoreGive(xSyncSemaphore);
    vTaskDelete(NULL);
}

void vControllerTask(void *pvParameters) {

    xTaskCreate(vTaskMemoryAlignmentTest, "MemAlign", configMINIMAL_STACK_SIZE * 2, NULL, mainTASK_PRIORITY, NULL);
    xSemaphoreTake(xSyncSemaphore, portMAX_DELAY);

    xTaskCreate(vTaskMemToMemDMA, "Mem2MemDMA", configMINIMAL_STACK_SIZE * 2, NULL, mainTASK_PRIORITY, NULL);
    xSemaphoreTake(xSyncSemaphore, portMAX_DELAY);

    xTaskCreate(vTaskUartTxDMA, "UartTxDMA", configMINIMAL_STACK_SIZE * 2, NULL, mainTASK_PRIORITY, NULL);
    xSemaphoreTake(xSyncSemaphore, portMAX_DELAY);

    xTaskCreate(vTaskUartRxDMA, "UartRxDMA", configMINIMAL_STACK_SIZE * 2, NULL, mainTASK_PRIORITY, NULL);
    xSemaphoreTake(xSyncSemaphore, portMAX_DELAY);

    xTaskCreate(vTaskDMAStatusCheck, "DMAStatus", configMINIMAL_STACK_SIZE * 2, NULL, mainTASK_PRIORITY, NULL);
    xSemaphoreTake(xSyncSemaphore, portMAX_DELAY);

    xTaskCreate(vTaskMixedUart, "MixedUart", configMINIMAL_STACK_SIZE * 2, NULL, mainTASK_PRIORITY, NULL);
    xSemaphoreTake(xSyncSemaphore, portMAX_DELAY);

    xTaskCreate(vTaskMpuTest, "MPUTest", configMINIMAL_STACK_SIZE * 2, NULL, mainTASK_PRIORITY, NULL);
    xSemaphoreTake(xSyncSemaphore, portMAX_DELAY);

    uart_printf("All tasks completed.\n");
    vTaskDelete(NULL); // Done
}

int main(void) {
    uart_printf("=== Enhanced System Initialization ===\n");
    
    // Initialize UART first
    uart_init(115200);
    uart_printf("UART initialized at 115200 baud\n");
    
    // Print system info
    uart_printf("EDMA Base: 0x%08X\n", EDMA_BASE);
    uart_printf("TCD Base:  0x%08X\n", TCD_BASE);
    uart_printf("UART Base: 0x%08X\n", UART_BASE_ADDR);
    
    // Print buffer addresses and alignment
    uart_printf("src_buffer @ 0x%08X (size: %d bytes)\n", (uint32_t)src_buffer, sizeof(src_buffer));
    uart_printf("dst_buffer @ 0x%08X (size: %d bytes)\n", (uint32_t)dst_buffer, sizeof(dst_buffer));
    
    // Initialize all DMA channels to known state
    uart_printf("Resetting all DMA channels...\n");
    for (int ch = 0; ch < 3; ch++) {
        dma_reset_channel(ch);
    }
    
    uart_printf("Creating semaphore to handle tasks...\n");

    xSyncSemaphore = xSemaphoreCreateBinary();
    if (xSyncSemaphore == NULL) {
        uart_printf("Failed to create semaphore\n");
        while (1);
    }

    BaseType_t result = xTaskCreate(
        vControllerTask, // Task function
        "Controller", // Task name
        configMINIMAL_STACK_SIZE * 2, // Stack size
        NULL, // Parameters
        mainTASK_PRIORITY, // Priority
        NULL // Task handle
    );
    
    if (result != pdPASS) {
        uart_printf("ERROR: Failed to create task!\n");
        while(1);  // Halt system
    }
    
    uart_printf("Starting FreeRTOS scheduler...\n");
    
    // Start the FreeRTOS scheduler
    vTaskStartScheduler();
    
    // Should never reach here
    uart_printf("ERROR: Scheduler returned!\n");
    while(1);
}