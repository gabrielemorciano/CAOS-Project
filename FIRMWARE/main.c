#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"
#include <stdio.h>
#include <string.h>
#include "uart.h"
#include "mpu.h"
#include "dma.h"
#include "queue.h"

#define mainTASK_PRIORITY 2 

SemaphoreHandle_t xSyncSemaphore;

extern uint32_t *_heap_top;

// Interrupt counters
volatile uint32_t dma_interrupt_count[4] = {0};
volatile uint32_t uart_interrupt_count = 0;
volatile bool interrupt_test_running = false;

// Initialize buffers with known values
uint32_t src_buffer[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
uint32_t dst_buffer[8] = { 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF,
                           0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF };

// Interrupt configuration function
void configure_interrupts(void) {
    uart_printf("Configuring DMA and UART interrupts...\n");

    // Clear DONE bits
    for (int ch = 0; ch < 4; ch++) {
        volatile uint32_t *ch_csr = (volatile uint32_t *)(EDMA_BASE + 0x100 + (ch * 4));
        *ch_csr = (1 << 1);
    }

    // Enable DMA IRQs (NVIC_ISER0)
    volatile uint32_t *nvic_iser0 = (volatile uint32_t*)0xE000E100;
    *nvic_iser0 |= (1 << 4);  // DMA CH0
    *nvic_iser0 |= (1 << 5);  // DMA CH1
    *nvic_iser0 |= (1 << 6);  // DMA CH2
    *nvic_iser0 |= (1 << 7);  // DMA CH3

    // Enable UART IRQ (NVIC_ISER4 for IRQ 141)
    volatile uint32_t *nvic_iser4 = (volatile uint32_t*)0xE000E110;
    *nvic_iser4 |= (1 << (141 - 128));  // LPUART0

    // Global IRQ enable
    __asm volatile ("cpsie i" : : : "memory");

    uart_printf("Interrupts enabled.\n");
}

void vTaskMemoryAlignmentTest(void *pvParameters) {
    // Test 1: Memory alignment test
    (void) pvParameters;
    uart_printf("=== Testing memory alignment ===\n");
    uart_printf("src_buffer address: 0x%08X (aligned: %s)\n", 
               (uint32_t)src_buffer, 
               ((uint32_t)src_buffer % 4 == 0) ? "YES" : "NO");
    uart_printf("dst_buffer address: 0x%08X (aligned: %s)\n", 
               (uint32_t)dst_buffer, 
               ((uint32_t)dst_buffer % 4 == 0) ? "YES" : "NO");
    if (((uint32_t)src_buffer % 4 != 0) || ((uint32_t)dst_buffer % 4 != 0)) {
        uart_printf("ERROR: Buffers not properly aligned. Aborting tests.\n");
        vTaskDelete(NULL);
    }
    xSemaphoreGive(xSyncSemaphore);
    vTaskDelete(NULL);
}

void vTaskMemToMemDMA(void *pvParameters) {
    // Test 2: Memory-to-Memory DMA (uses Channel 0) with debug and interrupt monitoring
    (void) pvParameters;
    size_t num_elements = sizeof(src_buffer) / sizeof(src_buffer[0]);
    uart_printf("=== Testing Memory-to-Memory DMA transfer with IRQ ===\n");
    
    // Monitor interrupt count before transfer
    uint32_t irq_before = dma_interrupt_count[DMA_CHANNEL_MEM2MEM];
    TickType_t t0 = xTaskGetTickCount();
    
    dma_test_transfer();
    
    // Wait for interrupt with timeout
    vTaskDelay(pdMS_TO_TICKS(50));
    uint32_t irq_after = dma_interrupt_count[DMA_CHANNEL_MEM2MEM];
    uint32_t latency = pdTICKS_TO_MS(xTaskGetTickCount() - t0);
    
    uart_printf("DMA IRQ: %s (+%lu), Latency: ~%lums\n", 
                irq_after > irq_before ? "✓ FIRED" : "✗ MISSING", 
                irq_after - irq_before, latency);
    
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

    uart_printf("Retrying memory-to-memory transfer test...\n");
    
    // Change source data
    for (size_t i = 0; i < num_elements; i++) {
        src_buffer[i] = (i + 1) * 10;  // 10, 20, 30, etc.
    }
    
    // Reset destination
    for (size_t i = 0; i < num_elements; i++) {
        dst_buffer[i] = 0x55555555;
    }
    
    irq_before = dma_interrupt_count[DMA_CHANNEL_MEM2MEM];
    dma_test_transfer();
    vTaskDelay(pdMS_TO_TICKS(50));
    irq_after = dma_interrupt_count[DMA_CHANNEL_MEM2MEM];
    uart_printf("Second transfer IRQ: %s (+%lu)\n", 
                irq_after > irq_before ? "✓ FIRED" : "✗ MISSING", 
                irq_after - irq_before);
    uart_printf("Second Memory-to-Memory DMA transfer analysis:\n");
    bool transfer_success2 = true;
    for (size_t i = 0; i < num_elements; i++) {
        uart_printf("dst_buffer[%d] = %d (expected: %d) %s\n", 
                   i, dst_buffer[i], src_buffer[i],
                   (dst_buffer[i] == src_buffer[i]) ? "yes" : "no");
        if (dst_buffer[i] != src_buffer[i]) {
            transfer_success2 = false;
        }
    }
    uart_printf("Memory-to-Memory transfer: %s\n", transfer_success2 ? "SUCCESS" : "FAILED");
    
    xSemaphoreGive(xSyncSemaphore);
    vTaskDelete(NULL);
}

void vTaskUartTxDMA(void *pvParameters) {
    // Test 4: UART DMA transmission (uses Channel 1) with interrupt monitoring
    (void) pvParameters;
    uart_printf("=== Testing UART transmission using DMA with IRQ ===\n");
    
    // Reset the UART TX channel first
    dma_reset_channel(DMA_CHANNEL_UART_TX);

    char dma_uart_buffer[] = "Hello from UART DMA with IRQ!";
    uart_printf("About to send: \"%s\" (%d bytes)\n", dma_uart_buffer, strlen(dma_uart_buffer));
    
    // Monitor interrupt count
    uint32_t irq_before = dma_interrupt_count[DMA_CHANNEL_UART_TX];
    TickType_t t0 = xTaskGetTickCount();
    
    bool dma_started = uart_send_dma((uint8_t *)dma_uart_buffer, strlen(dma_uart_buffer));
    
    if (dma_started) {
        // Wait for completion
        vTaskDelay(pdMS_TO_TICKS(100));
        uint32_t irq_after = dma_interrupt_count[DMA_CHANNEL_UART_TX];
        uint32_t latency = pdTICKS_TO_MS(xTaskGetTickCount() - t0);
        
        uart_printf("\nUART DMA transmission completed successfully.\n");
        uart_printf("UART TX IRQ: %s (+%lu), Latency: ~%lums\n", 
                    irq_after > irq_before ? "✓ FIRED" : "✗ MISSING", 
                    irq_after - irq_before, latency);
    } else {
        uart_printf("UART DMA transmission failed to start.\n");
    }
    
    xSemaphoreGive(xSyncSemaphore);
    vTaskDelete(NULL);
}

void vTaskUartRxDMA(void *pvParameters) {
    (void)pvParameters;

    const char test_data[] = "RX_TEST";
    const size_t len = strlen(test_data);
    static uint8_t rx_buffer[16];
    memset(rx_buffer, 0xCC, sizeof(rx_buffer));

    uart_printf("=== UART RX DMA Test (Per-byte simulated RX) ===\n");

    for (size_t i = 0; i < len; ++i) {
        uart_printf("Configuring DMA for byte %zu: '%c'\n", i, test_data[i]);

        if (!uart_receive_dma(&rx_buffer[i], 1)) {
            uart_printf("DMA RX config FAILED for byte %zu\n", i);
            continue;
        }

        /* Abilita il DMA sulla UART (assicurati che uart_receive_dma abbia impostato
           dma_rx_active = true prima possibile) */
        volatile uint32_t *ctrl = (volatile uint32_t *)UART_CTRL_REG;
        *ctrl |= LPUART_CTRL_DMA_RX_EN;

        /* Ora simuliamo il byte — usiamo loopback write in uart_simulate_rx_byte()
           che farà partire l'emulazione RX sul device host */
        uart_simulate_rx_byte((uint8_t)test_data[i]);

        /* Aspetta che il DMA completi, con timeout */
        TickType_t t0 = xTaskGetTickCount();
        const TickType_t timeout = pdMS_TO_TICKS(200);
        while (dma_rx_active && (xTaskGetTickCount() - t0) < timeout) {
            vTaskDelay(pdMS_TO_TICKS(1));
        }

        if (dma_rx_active) {
            uart_printf("[UART RX] WARNING: DMA RX still active after %lu ms (timeout)\n",
                        pdTICKS_TO_MS(timeout));
            /* Forza reset canale per evitare blocco dei successivi test */
            dma_reset_channel(DMA_CHANNEL_UART_RX);
            dma_rx_active = false;
        } else {
            uart_printf("[UART RX] DMA RX finished\n");
        }

        /* piccola pausa per stabilità (opzionale) */
        vTaskDelay(pdMS_TO_TICKS(5));
    }

    // 🔍 Verifica IRQ e dati ricevuti
    bool irq_ok  = (dma_interrupt_count[DMA_CHANNEL_UART_RX] == len);
    bool data_ok = (memcmp(rx_buffer, test_data, len) == 0);

    uart_printf("DMA RX IRQ count = %lu (expected %zu) -> %s\n",
                dma_interrupt_count[DMA_CHANNEL_UART_RX],
                len,
                irq_ok ? "OK" : "FAIL");
    uart_printf("RX buffer = \"%.*s\" -> %s\n",
                (int)len, rx_buffer,
                data_ok ? "OK" : "FAIL");
    uart_printf("UART RX DMA Test: %s\n\n",
                (irq_ok && data_ok) ? "SUCCESS" : "FAILED");

    xSemaphoreGive(xSyncSemaphore);
    vTaskDelete(NULL);
}


void vTaskDMAStatusCheck(void *pvParameters) {
    // Test 6: Check DMA channel status and interrupt summary
    (void) pvParameters;
    uart_printf("=== Checking DMA channel status and IRQ summary ===\n");
    uart_printf("Mem2Mem: %s\n", dma_is_channel_busy(DMA_CHANNEL_MEM2MEM) ? "BUSY" : "IDLE");
    uart_printf("UART TX: %s\n", dma_is_channel_busy(DMA_CHANNEL_UART_TX) ? "BUSY" : "IDLE");
    uart_printf("UART RX: %s\n", dma_is_channel_busy(DMA_CHANNEL_UART_RX) ? "BUSY" : "IDLE");
    
    // Print interrupt summary
    uart_printf("\nInterrupt Summary:\n");
    for (int ch = 0; ch < 4; ch++) {
        uart_printf("DMA CH%d: %lu interrupts\n", ch, dma_interrupt_count[ch]);
    }
    uart_printf("UART: %lu interrupts\n", uart_interrupt_count);
    
    xSemaphoreGive(xSyncSemaphore);
    vTaskDelete(NULL);
}

void vTaskMixedUart(void *pvParameters) {
    // Test 7: Mixed UART usage (normal + DMA) with interrupt monitoring
    (void) pvParameters;
    uart_printf("=== Testing mixed UART usage with IRQ ===\n");
    uart_printf("This message uses normal UART (uart_printf).\n");
    
    char mixed_dma_buffer[] = "This message uses DMA with IRQ!\n";
    uint32_t irq_before = dma_interrupt_count[DMA_CHANNEL_UART_TX];
    
    uart_send_dma((uint8_t *)mixed_dma_buffer, strlen(mixed_dma_buffer));
    vTaskDelay(pdMS_TO_TICKS(100));
    
    uint32_t irq_after = dma_interrupt_count[DMA_CHANNEL_UART_TX];
    uart_printf("Back to normal UART after DMA.\n");
    uart_printf("Mixed UART IRQ: %s (+%lu)\n", 
                irq_after > irq_before ? "✓ FIRED" : "✗ MISSING", 
                irq_after - irq_before);
    
    xSemaphoreGive(xSyncSemaphore);
    vTaskDelete(NULL);
}

void vTaskMpuTest(void *pvParameters) {
    // Test 8: MPU protection test
    (void) pvParameters;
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
    (void) pvParameters;

    xTaskCreate(vTaskMemoryAlignmentTest, "MemAlign", configMINIMAL_STACK_SIZE * 4, NULL, mainTASK_PRIORITY, NULL);
    xSemaphoreTake(xSyncSemaphore, portMAX_DELAY);

    xTaskCreate(vTaskMemToMemDMA, "Mem2MemDMA", configMINIMAL_STACK_SIZE * 4, NULL, mainTASK_PRIORITY, NULL);
    xSemaphoreTake(xSyncSemaphore, portMAX_DELAY);

    xTaskCreate(vTaskUartTxDMA, "UartTxDMA", configMINIMAL_STACK_SIZE * 4, NULL, mainTASK_PRIORITY, NULL);
    xSemaphoreTake(xSyncSemaphore, portMAX_DELAY);

    xTaskCreate(vTaskUartRxDMA, "UartRxDMA", configMINIMAL_STACK_SIZE * 4, NULL, mainTASK_PRIORITY, NULL);
    xSemaphoreTake(xSyncSemaphore, portMAX_DELAY);

    xTaskCreate(vTaskDMAStatusCheck, "DMAStatus", configMINIMAL_STACK_SIZE * 4, NULL, mainTASK_PRIORITY, NULL);
    xSemaphoreTake(xSyncSemaphore, portMAX_DELAY);

    xTaskCreate(vTaskMixedUart, "MixedUart", configMINIMAL_STACK_SIZE * 4, NULL, mainTASK_PRIORITY, NULL);
    xSemaphoreTake(xSyncSemaphore, portMAX_DELAY);

    xTaskCreate(vTaskMpuTest, "MPUTest", configMINIMAL_STACK_SIZE * 4, NULL, mainTASK_PRIORITY, NULL);
    xSemaphoreTake(xSyncSemaphore, portMAX_DELAY);

    uart_printf("All tasks completed.\n");
    uart_printf("\n=== FINAL INTERRUPT SUMMARY ===\n");
    for (int ch = 0; ch < 4; ch++) {
        uart_printf("DMA CH%d total interrupts: %lu\n", ch, dma_interrupt_count[ch]);
    }
    uart_printf("UART total interrupts: %lu\n", uart_interrupt_count);
    
    vTaskDelete(NULL); // Done
}

int main(void) {
    uart_printf("=== Enhanced System Initialization with Interrupts ===\n");
    
    // Initialize UART first
    uart_init(115200);
    uart_printf("UART initialized at 115200 baud\n");

    // Configure interrupt system
    configure_interrupts();
    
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
        configMINIMAL_STACK_SIZE * 4, // Stack size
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