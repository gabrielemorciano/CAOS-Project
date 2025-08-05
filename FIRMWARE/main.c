#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include <string.h>
#include "uart.h"
#include "mpu.h"
#include "dma.h"

#define mainTASK_PRIORITY 2 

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

// Enhanced interrupt testing function
void test_interrupt_system(void) {
    uart_printf("\n=== ENHANCED INTERRUPT TESTING ===\n");
    
    // Reset interrupt counters
    for (int i = 0; i < 4; i++) {
        dma_interrupt_count[i] = 0;
    }
    uart_interrupt_count = 0;
    interrupt_test_running = true;
    
    uart_printf("Interrupt counters reset. Starting tests...\n");
    
    // Test 1: DMA Memory-to-Memory Transfer with Interrupt Monitoring
    uart_printf("\n1. Testing DMA Memory-to-Memory with interrupt monitoring...\n");
    uart_printf("Expected: DMA Channel 0 interrupt should fire\n");
    
    uint32_t dma_count_before = dma_interrupt_count[DMA_CHANNEL_MEM2MEM];
    uart_printf("DMA Channel %d interrupt count before: %lu\n", 
                DMA_CHANNEL_MEM2MEM, dma_count_before);
    
    dma_test_transfer();
    
    // Wait a bit for interrupt processing
    vTaskDelay(pdMS_TO_TICKS(100));
    
    uint32_t dma_count_after = dma_interrupt_count[DMA_CHANNEL_MEM2MEM];
    uart_printf("DMA Channel %d interrupt count after: %lu\n", 
                DMA_CHANNEL_MEM2MEM, dma_count_after);
    
    if (dma_count_after > dma_count_before) {
        uart_printf("✓ DMA Memory-to-Memory interrupt: SUCCESS (+%lu interrupts)\n", 
                    dma_count_after - dma_count_before);
    } else {
        uart_printf("✗ DMA Memory-to-Memory interrupt: FAILED (no interrupt received)\n");
    }
    
    // Test 2: UART TX DMA with Interrupt Monitoring
    uart_printf("\n2. Testing UART TX DMA with interrupt monitoring...\n");
    
    uint32_t uart_tx_count_before = dma_interrupt_count[DMA_CHANNEL_UART_TX];
    uart_printf("DMA Channel %d (UART TX) interrupt count before: %lu\n", 
                DMA_CHANNEL_UART_TX, uart_tx_count_before);
    
    char test_message[] = "DMA UART TX Test Message!\n";
    bool tx_success = uart_send_dma((uint8_t *)test_message, strlen(test_message));
    
    vTaskDelay(pdMS_TO_TICKS(100));
    
    uint32_t uart_tx_count_after = dma_interrupt_count[DMA_CHANNEL_UART_TX];
    uart_printf("DMA Channel %d (UART TX) interrupt count after: %lu\n", 
                DMA_CHANNEL_UART_TX, uart_tx_count_after);
    
    if (tx_success && uart_tx_count_after > uart_tx_count_before) {
        uart_printf("✓ UART TX DMA interrupt: SUCCESS (+%lu interrupts)\n", 
                    uart_tx_count_after - uart_tx_count_before);
    } else {
        uart_printf("✗ UART TX DMA interrupt: FAILED (tx_success=%d, interrupts=%lu)\n", 
                    tx_success, uart_tx_count_after - uart_tx_count_before);
    }
    
    // Test 3: Multiple DMA Channel Interrupt Test
    uart_printf("\n3. Testing multiple DMA channels simultaneously...\n");
    
    // Store initial counts
    uint32_t initial_counts[4];
    for (int i = 0; i < 4; i++) {
        initial_counts[i] = dma_interrupt_count[i];
        uart_printf("Channel %d initial count: %lu\n", i, initial_counts[i]);
    }
    
    // Trigger multiple DMA operations
    uart_printf("Triggering multiple DMA operations...\n");
    
    // Memory-to-memory again
    dma_test_transfer();
    
    // UART TX
    char multi_test[] = "Multi-channel test!\n";
    uart_send_dma((uint8_t *)multi_test, strlen(multi_test));
    
    // Wait for all operations to complete
    vTaskDelay(pdMS_TO_TICKS(200));
    
    // Check results
    uart_printf("Final interrupt counts:\n");
    bool multi_success = false;
    for (int i = 0; i < 4; i++) {
        uint32_t final_count = dma_interrupt_count[i];
        uint32_t diff = final_count - initial_counts[i];
        uart_printf("Channel %d: %lu (+%lu)\n", i, final_count, diff);
        if (diff > 0) multi_success = true;
    }
    
    if (multi_success) {
        uart_printf("✓ Multiple DMA interrupt test: SUCCESS\n");
    } else {
        uart_printf("✗ Multiple DMA interrupt test: FAILED\n");
    }
    
    // Test 4: Interrupt Latency Test
    uart_printf("\n4. Testing interrupt response time...\n");
    
    TickType_t start_time = xTaskGetTickCount();
    dma_test_transfer();
    
    // Wait for interrupt
    while (dma_interrupt_count[DMA_CHANNEL_MEM2MEM] == dma_count_after) {
        vTaskDelay(pdMS_TO_TICKS(1));
        if (xTaskGetTickCount() - start_time > pdMS_TO_TICKS(1000)) {
            break; // Timeout
        }
    }
    
    TickType_t end_time = xTaskGetTickCount();
    uint32_t latency_ms = pdTICKS_TO_MS(end_time - start_time);
    
    uart_printf("Interrupt latency: ~%lu ms\n", latency_ms);
    if (latency_ms < 100) {
        uart_printf("✓ Interrupt latency: GOOD\n");
    } else {
        uart_printf("⚠ Interrupt latency: HIGH\n");
    }
    
    // Test 5: Interrupt Status Summary
    uart_printf("\n5. Final interrupt status summary:\n");
    uart_printf("=== INTERRUPT STATISTICS ===\n");
    for (int i = 0; i < 4; i++) {
        uart_printf("DMA Channel %d interrupts: %lu\n", i, dma_interrupt_count[i]);
    }
    uart_printf("UART interrupts: %lu\n", uart_interrupt_count);
    
    // Calculate total interrupts
    uint32_t total_interrupts = uart_interrupt_count;
    for (int i = 0; i < 4; i++) {
        total_interrupts += dma_interrupt_count[i];
    }
    uart_printf("Total interrupts processed: %lu\n", total_interrupts);
    
    if (total_interrupts > 0) {
        uart_printf("✓ OVERALL INTERRUPT SYSTEM: WORKING\n");
    } else {
        uart_printf("✗ OVERALL INTERRUPT SYSTEM: NOT WORKING\n");
    }
    
    interrupt_test_running = false;
    uart_printf("=== INTERRUPT TESTING COMPLETE ===\n");
}

void vTask1(void *pvParameters) {
    (void) pvParameters;

    uart_printf("=== Starting Enhanced System Tests ===\n");

    // Run standard DMA tests first
    uart_printf("\n--- STANDARD FUNCTIONALITY TESTS ---\n");
    
    // Test 1: Memory-to-Memory DMA
    uart_printf("\n1. DMA Mem2Mem (interrupt-driven)...\n");
    uint32_t before = dma_interrupt_count[DMA_CHANNEL_MEM2MEM];
    dma_test_transfer();                      // lancia il transfer
    vTaskDelay(pdMS_TO_TICKS(50));            // lascia il tempo all'IRQ di arrivare

    uint32_t after = dma_interrupt_count[DMA_CHANNEL_MEM2MEM];
    if (after > before) {
        uart_printf("✓ Mem2Mem IRQ ok (+%lu)\n", after - before);
    } else {
        uart_printf("✗ Mem2Mem IRQ missing\n");
    }

    // Test 2: UART DMA transmission
    uart_printf("\n2. Standard UART DMA transmission...\n");
    before = dma_interrupt_count[DMA_CHANNEL_UART_TX];
    bool ok = uart_send_dma((uint8_t *)"Hello IRQ DMA!\n", strlen("Hello IRQ DMA!\n"));
    vTaskDelay(pdMS_TO_TICKS(200));

    after = dma_interrupt_count[DMA_CHANNEL_UART_TX];
    if (ok && after > before) {
        uart_printf("✓ UART TX IRQ ok (+%lu)\n", after - before);
    } else {
        uart_printf("✗ UART TX IRQ missing\n");
    }

    // Test 3: Enhanced Interrupt Testing
    uart_printf("\n3. Multi‐channel DMA interrupt test...\n");
    // Salva contatori iniziali
    uint32_t init_cnt[4];
    for (int ch = 0; ch < 4; ch++) {
        init_cnt[ch] = dma_interrupt_count[ch];
    }

    // Innesca due trasferimenti
    dma_test_transfer();   // CH0
    uart_send_dma((uint8_t *)"Multi‐chan\n", strlen("Multi‐chan\n")); // CH1

    // Attendi IRQ
    vTaskDelay(pdMS_TO_TICKS(100));

    // Rileva e stampa
    bool any = false;
    for (int ch = 0; ch < 4; ch++) {
        uint32_t diff = dma_interrupt_count[ch] - init_cnt[ch];
        uart_printf("Channel %d: +%lu IRQs\n", ch, diff);
        if (diff) any = true;
    }
    uart_printf(any
        ? "✓ Multi‐channel IRQs detected\n"
        : "✗ No multi‐channel IRQs\n");

    // Test 4: System Status Check
    uart_printf("\n4. DMA interrupt latency test...\n");
    uint32_t before_ticks = xTaskGetTickCount();
    dma_test_transfer();
    do {
        vTaskDelay(pdMS_TO_TICKS(1));
    } while (dma_interrupt_count[DMA_CHANNEL_MEM2MEM] == init_cnt[DMA_CHANNEL_MEM2MEM]
            && (xTaskGetTickCount() - before_ticks) < pdMS_TO_TICKS(1000));
    uint32_t latency = pdTICKS_TO_MS(xTaskGetTickCount() - before_ticks);
    uart_printf("Latency: ~%lu ms\n", latency);
    uart_printf(latency < 100
        ? "✓ Low latency\n"
        : "⚠ High latency\n");


    // Test 5: MPU protection test
    uart_printf("\n5. Testing MPU protection:\n");
    uart_printf("Attempting to access heap guard page...\n");
    uint32_t *heap_guard = (uint32_t *)((uint32_t)&_heap_top + 0x100);
    uart_printf("Address to access: 0x%08X\n", (uint32_t)heap_guard);
    
    // This will trigger an MPU fault and jump to the fault handler
    uart_printf("About to trigger MPU fault...\n");
    *heap_guard = 0xDEADBEEF;

    vTaskDelete(NULL);
}

int main(void) {
    uart_printf("=== Enhanced S32K3X8 System Initialization ===\n");
    
    // Initialize UART first
    uart_init(115200);
    uart_printf("UART initialized at 115200 baud\n");

    uart_printf("Initializing interrupt system...\n");
    configure_dma_interrupts_properly();

    __asm volatile ("cpsie i" : : : "memory");
    
    // Enable specific DMA and UART interrupts in NVIC
    // NVIC_ISER0 for IRQs 0-31 (DMA channels 0-3 are IRQs 4-7)
    volatile uint32_t *nvic_iser0 = (volatile uint32_t*)0xE000E100;
    *nvic_iser0 |= (1 << 4);  // Enable DMA Channel 0 (IRQ 4)
    *nvic_iser0 |= (1 << 5);  // Enable DMA Channel 1 (IRQ 5)
    *nvic_iser0 |= (1 << 6);  // Enable DMA Channel 2 (IRQ 6)
    *nvic_iser0 |= (1 << 7);  // Enable DMA Channel 3 (IRQ 7)
    
    // NVIC_ISER4 for IRQs 128-159 (LPUART0 is IRQ 141)
    volatile uint32_t *nvic_iser4 = (volatile uint32_t*)0xE000E110;
    *nvic_iser4 |= (1 << (141 - 128));  // Enable LPUART0 (IRQ 141)
    
    uart_printf("Interrupts enabled: DMA (IRQ 4-7), UART (IRQ 141)\n");
    
    // Print system info
    uart_printf("System Configuration:\n");
    uart_printf("- EDMA Base: 0x%08X\n", EDMA_BASE);
    uart_printf("- TCD Base:  0x%08X\n", TCD_BASE);
    uart_printf("- UART Base: 0x%08X\n", UART_BASE_ADDR);
    
    
    // Print buffer addresses and alignment
    uart_printf("Buffer Configuration:\n");
    uart_printf("- src_buffer @ 0x%08X (size: %d bytes)\n", (uint32_t)src_buffer, sizeof(src_buffer));
    uart_printf("- dst_buffer @ 0x%08X (size: %d bytes)\n", (uint32_t)dst_buffer, sizeof(dst_buffer));
    
    // Initialize all DMA channels to known state
    uart_printf("Initializing DMA channels...\n");
    for (int ch = 0; ch < 4; ch++) {
        dma_reset_channel(ch);
        uart_printf("- Channel %d: RESET\n", ch);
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
    uart_printf("=== System Ready ===\n");
    
    // Start the FreeRTOS scheduler
    vTaskStartScheduler();
    
    // Should never reach here
    uart_printf("ERROR: Scheduler returned!\n");
    while(1);
}