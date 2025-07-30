#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include <string.h>
#include "uart.h"
#include "mpu.h"
#include "dma.h"


#define mainTASK_PRIORITY 2 

extern uint32_t *_heap_top;

// Initialize buffers with known values
uint32_t src_buffer[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
uint32_t dst_buffer[8] = { 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF,
                           0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF };

void vTask1(void *pvParameters) {
    (void) pvParameters;

    size_t num_elements = sizeof(src_buffer) / sizeof(src_buffer[0]); // Dynamic size
    
    uart_printf("=== Starting Enhanced DMA Tests ===\n");

    // Test 1: Memory-to-Memory DMA (uses Channel 0) with debug
    uart_printf("\n1. Testing Memory-to-Memory DMA transfer...\n");
    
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

    // Test 2: UART DMA transmission (uses Channel 1)
    uart_printf("\n2. Testing UART transmission using DMA...\n");
    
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

    // Test 3: Check DMA channel status
    uart_printf("\n3. Checking DMA channel status...\n");
    uart_printf("Channel 0 (Mem2Mem) busy: %s\n", dma_is_channel_busy(DMA_CHANNEL_MEM2MEM) ? "YES" : "NO");
    uart_printf("Channel 1 (UART TX) busy: %s\n", dma_is_channel_busy(DMA_CHANNEL_UART_TX) ? "YES" : "NO");
    uart_printf("Channel 2 (UART RX) busy: %s\n", dma_is_channel_busy(DMA_CHANNEL_UART_RX) ? "YES" : "NO");

    // Test 4: Memory alignment test
    uart_printf("\n4. Testing memory alignment...\n");
    uart_printf("src_buffer address: 0x%08X (aligned: %s)\n", 
               (uint32_t)src_buffer, 
               ((uint32_t)src_buffer % 4 == 0) ? "YES" : "NO");
    uart_printf("dst_buffer address: 0x%08X (aligned: %s)\n", 
               (uint32_t)dst_buffer, 
               ((uint32_t)dst_buffer % 4 == 0) ? "YES" : "NO");

    // Test 5: Mixed UART usage (normal + DMA)
    uart_printf("\n5. Testing mixed UART usage...\n");
    uart_printf("This message uses normal UART (uart_printf).\n");
    
    char mixed_dma_buffer[] = "This message uses DMA!\n";
    uart_send_dma((uint8_t *)mixed_dma_buffer, strlen(mixed_dma_buffer));
    uart_printf("Back to normal UART after DMA.\n");

    // Test 6: UART RX DMA setup

    uart_printf("\n6. Setting up UART RX DMA...\n");
    static uint8_t rx_buffer[16];
    const char test_data[] = "TestRX123";
    const size_t len = strlen(test_data);

    // Initialize buffer with known pattern (0xFF)
    memset(rx_buffer, 0xFF, len);

    uart_printf("Test: UART reception simulation using DMA (optimized configuration)\n");
    uart_printf("Data to transfer: \"%s\" (%u bytes)\n", test_data, (unsigned)len);
    uart_printf("Received: ");

    // Loop to simulate UART data arrival and DMA transfer per byte
    bool all_transfers_ok = true;
    for (size_t i = 0; i < len; i++) {
        // uart_printf("Simulating reception of character %u: '%c'\n", (unsigned)i, test_data[i]);
        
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
    } else {
        if (!all_transfers_ok) {
            uart_printf("DMA transfer errors occurred\n");
        }
        if (!data_match) {
            uart_printf("Received data does not match expected values\n");
        }
    }

    // Test 7: Register dump
    uart_printf("\n7. DMA Register dump:\n");
    uart_printf("EDMA_BASE: 0x%08X\n", EDMA_BASE);
    uart_printf("TCD_BASE:  0x%08X\n", TCD_BASE);
    for (int ch = 0; ch < 3; ch++) {
        uart_printf("Channel %d CSR: 0x%08X\n", ch, CH_CSR(ch));
    }

    // Test 8: Try a second memory transfer to see if it works consistently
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

    // Test 9: MPU protection test (as before)
    uart_printf("\n9. Testing MPU protection:\n");
    uart_printf("Attempting to access heap guard page...\n");
    uint32_t *heap_guard = (uint32_t *)((uint32_t)&_heap_top + 0x100);
    uart_printf("Address to access: 0x%08X\n", (uint32_t)heap_guard);
    
    // This will trigger an MPU fault and jump to the fault handler
    *heap_guard = 0xDEADBEEF;

    vTaskDelete(NULL);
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
    
    uart_printf("Creating main task...\n");
    
    BaseType_t result = xTaskCreate(
        vTask1,                    // Task function
        "MainTask",                // Task name
        configMINIMAL_STACK_SIZE * 4,  // Stack size 
        NULL,                      // Parameters
        mainTASK_PRIORITY,         // Priority
        NULL                       // Task handle
    );
    
    if (result != pdPASS) {
        uart_printf("ERROR: Failed to create main task!\n");
        while(1);  // Halt system
    }
    
    uart_printf("Starting FreeRTOS scheduler...\n");
    
    // Start the FreeRTOS scheduler
    vTaskStartScheduler();
    
    // Should never reach here
    uart_printf("ERROR: Scheduler returned!\n");
    while(1);
}