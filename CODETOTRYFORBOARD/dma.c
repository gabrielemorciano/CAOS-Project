#include "dma.h"
#include "uart.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdint.h>

// Memory-to-memory DMA test 
void dma_test_transfer(void)
{
    uart_printf("Starting DMA transfer\n");

    // Dynamically calculate number of elements and size of each element
    size_t num_elements = sizeof(src_buffer) / sizeof(src_buffer[0]);   // Total number of elements
    size_t element_size = sizeof(src_buffer[0]);    // Size of each element
    size_t total_bytes  = num_elements * element_size;  // Total bytes to transfer

    // Print initial state of source buffer
    uart_printf("src_buffer: ");
    for (size_t i = 0; i < num_elements; i++) {
        uart_printf("%lu", src_buffer[i]);  // Print each element in src_buffer
        if (i < num_elements - 1) uart_printf(", ");
    }
    uart_printf("\n");

    uart_printf("dst_buffer before transfer: ");    // Print initial state of destination buffer
    for (size_t i = 0; i < num_elements; i++) {
        uart_printf("%lu", dst_buffer[i]);  // Print each element in dst_buffer
        if (i < num_elements - 1) uart_printf(", ");
    }
    uart_printf("\n");

    // CRITICAL: Reset DMA channel first
    CH_CSR(DMA_CHANNEL_MEM2MEM) = 0;  // Clear any previous state
    
    // Configure the TCD (Transfer Control Descriptor) 
    TCD_SADDR(DMA_CHANNEL_MEM2MEM)    = (uint32_t)src_buffer;   // Set source address to start of src_buffer
    TCD_SOFF(DMA_CHANNEL_MEM2MEM)     = (int16_t)element_size;  // Set source address offset per transfer

    uint16_t attr_size = 2; // 2 corresponds to 32-bit width
    TCD_ATTR(DMA_CHANNEL_MEM2MEM)     = (attr_size << 8) | attr_size;   // Set SSIZE and DSIZE in ATTR register

    TCD_NBYTES(DMA_CHANNEL_MEM2MEM)   = element_size;   // Set number of bytes per minor loop transfer
    TCD_SLAST(DMA_CHANNEL_MEM2MEM)    = -(int32_t)total_bytes;  // Source address correction after major loop

    TCD_DADDR(DMA_CHANNEL_MEM2MEM)    = (uint32_t)dst_buffer;   // Set destination address to start of dst_buffer
    TCD_DOFF(DMA_CHANNEL_MEM2MEM)     = (int16_t)element_size;  // Set destination address offset per transfer
    TCD_DLASTSGA(DMA_CHANNEL_MEM2MEM) = -(int32_t)total_bytes;  // Destination address correction after major loop

    TCD_CITER(DMA_CHANNEL_MEM2MEM)    = (uint16_t)num_elements; // Set current iteration count (minor loops to execute)
    TCD_BITER(DMA_CHANNEL_MEM2MEM)    = (uint16_t)num_elements; // Set beginning iteration count

    TCD_CSR(DMA_CHANNEL_MEM2MEM)      = (1 << 1);  // Set INTMAJOR bit to trigger interrupt after major loop

    // Debug: Print TCD configuration
    uart_printf("TCD Config - SADDR: 0x%08X, DADDR: 0x%08X\n", 
                (uint32_t)TCD_SADDR(DMA_CHANNEL_MEM2MEM), 
                (uint32_t)TCD_DADDR(DMA_CHANNEL_MEM2MEM));
    uart_printf("ATTR: 0x%04X, NBYTES: %d, CITER: %d\n", 
                TCD_ATTR(DMA_CHANNEL_MEM2MEM), 
                TCD_NBYTES(DMA_CHANNEL_MEM2MEM), 
                TCD_CITER(DMA_CHANNEL_MEM2MEM));

    // Start the DMA transfer
    CH_CSR(DMA_CHANNEL_MEM2MEM) = 1;  // Set START bit in channel control/status register

    // Wait for transfer completion with a timeout of 1000 ms
    dma_wait_for_completion(DMA_CHANNEL_MEM2MEM, 1000);

    // Clear DONE bit after completion
    if (CH_CSR(DMA_CHANNEL_MEM2MEM) & (1 << 1)) {
        CH_CSR(DMA_CHANNEL_MEM2MEM) |= (1 << 1);  // Clear DONE bit
    }

    // Print the result after DMA transfer
    uart_printf("dst_buffer after transfer: ");
    for (size_t i = 0; i < num_elements; i++) {
        uart_printf("%lu", dst_buffer[i]);  // Print each element in dst_buffer
        if (i < num_elements - 1) uart_printf(", ");
    }
    uart_printf("\n");
}

// UART TX DMA Transfer 
bool dma_uart_tx_transfer(uint32_t src_addr, uint32_t dst_addr, uint16_t length) {
    if (dma_is_channel_busy(DMA_CHANNEL_UART_TX) || length == 0) {
        uart_printf("DMA TX channel busy or invalid length\n");
        return false;
    }

    uart_printf("Starting UART DMA TX transfer of %d bytes\n", length);

    // Reset DMA channel first
    CH_CSR(DMA_CHANNEL_UART_TX) = 0;

    // Configure TCD for UART TX (memory to UART DATA register)
    TCD_SADDR(DMA_CHANNEL_UART_TX)    = src_addr;               // Source: data buffer
    TCD_SOFF(DMA_CHANNEL_UART_TX)     = 1;                      // Source offset: 1 byte per transfer
    TCD_ATTR(DMA_CHANNEL_UART_TX)     = (0 << 8) | 0;          // 8-bit transfers (SSIZE=0, DSIZE=0)
    TCD_NBYTES(DMA_CHANNEL_UART_TX)   = 1;                      // 1 byte per minor loop
    TCD_SLAST(DMA_CHANNEL_UART_TX)    = -(int32_t)length;       // Reset source after major loop
    
    TCD_DADDR(DMA_CHANNEL_UART_TX)    = dst_addr;               // Destination: UART DATA register
    TCD_DOFF(DMA_CHANNEL_UART_TX)     = 0;                      // Destination offset: 0 (same register)
    TCD_DLASTSGA(DMA_CHANNEL_UART_TX) = 0;                      // No destination adjustment
    
    TCD_CITER(DMA_CHANNEL_UART_TX)    = length;                 // Current iteration count
    TCD_BITER(DMA_CHANNEL_UART_TX)    = length;                 // Beginning iteration count
    TCD_CSR(DMA_CHANNEL_UART_TX)      = (1 << 1);              // Enable interrupt on major loop complete

    uart_printf("DMA TX transfer started\n");

    uart_printf("Waiting for DMA channel %d completion...\n", DMA_CHANNEL_UART_TX);

    // Start DMA transfer
    CH_CSR(DMA_CHANNEL_UART_TX) = 1;  // Set START bit

    // Wait for completion
    dma_wait_for_completion(DMA_CHANNEL_UART_TX, 1000);

    // Check if completed successfully and clear DONE bit
    if (CH_CSR(DMA_CHANNEL_UART_TX) & (1 << 1)) {
        CH_CSR(DMA_CHANNEL_UART_TX) |= (1 << 1);  // Clear DONE bit
        uart_printf("DMA TX transfer completed\n");
        return true;
    } else {
        uart_printf("DMA TX transfer timeout\n");
        return false;
    }
}

// UART RX DMA Transfer 
bool dma_uart_rx_transfer(uint32_t src_addr, uint32_t dst_addr, uint16_t length) {
    if (dma_is_channel_busy(DMA_CHANNEL_UART_RX) || length == 0) {
        uart_printf("DMA RX channel busy or invalid length\n");
        return false;
    }

    uart_printf("Starting UART DMA RX transfer of %d bytes\n", length);

    // Reset DMA channel first
    CH_CSR(DMA_CHANNEL_UART_RX) = 0;

    // Configure TCD for UART RX (UART DATA register to memory)
    TCD_SADDR(DMA_CHANNEL_UART_RX)    = src_addr;               // Source: UART DATA register
    TCD_SOFF(DMA_CHANNEL_UART_RX)     = 0;                      // Source offset: 0 (same register)
    TCD_ATTR(DMA_CHANNEL_UART_RX)     = (0 << 8) | 0;          // 8-bit transfers
    TCD_NBYTES(DMA_CHANNEL_UART_RX)   = 1;                      // 1 byte per minor loop
    TCD_SLAST(DMA_CHANNEL_UART_RX)    = 0;                      // No source adjustment
    
    TCD_DADDR(DMA_CHANNEL_UART_RX)    = dst_addr;               // Destination: buffer
    TCD_DOFF(DMA_CHANNEL_UART_RX)     = 1;                      // Destination offset: 1 byte per transfer
    TCD_DLASTSGA(DMA_CHANNEL_UART_RX) = -(int32_t)length;       // Reset destination after major loop
    
    TCD_CITER(DMA_CHANNEL_UART_RX)    = length;                 // Current iteration count
    TCD_BITER(DMA_CHANNEL_UART_RX)    = length;                 // Beginning iteration count
    TCD_CSR(DMA_CHANNEL_UART_RX)      = (1 << 1);              // Enable interrupt on major loop complete

    // Start DMA transfer
    CH_CSR(DMA_CHANNEL_UART_RX) = 1;  // Set START bit

    uart_printf("DMA RX transfer started\n");
    return true;  // RX is usually asynchronous
}

// Check if DMA channel is busy
bool dma_is_channel_busy(uint8_t channel) {
    return (CH_CSR(channel) & 1) != 0;  // Check if START bit is set
}

// Wait for DMA completion with timeout
void dma_wait_for_completion(uint8_t channel, uint32_t timeout_ms) {
    TickType_t start_time = xTaskGetTickCount();
    TickType_t timeout = start_time + pdMS_TO_TICKS(timeout_ms);
    
    while (!(CH_CSR(channel) & (1 << 1))) {  // Wait for DONE bit
        if (xTaskGetTickCount() >= timeout) {
            uart_printf("DMA Channel %d Timeout after %d ms\n", channel, timeout_ms);
            uart_printf("CH_CSR: 0x%08X\n", CH_CSR(channel));
            break;
        }
    }
    
    // TickType_t end_time = xTaskGetTickCount();
    // uint32_t elapsed = pdTICKS_TO_MS(end_time - start_time);
    // uart_printf("DMA channel %d completed in %d ms\n", channel, elapsed);
}

// Debug function to print TCD configuration
void dma_print_tcd_config(uint8_t channel) {
    uart_printf("=== TCD%d Configuration ===\n", channel);
    uart_printf("SADDR: 0x%08X\n", TCD_SADDR(channel));
    uart_printf("SOFF:  0x%04X\n", TCD_SOFF(channel));
    uart_printf("ATTR:  0x%04X\n", TCD_ATTR(channel));
    uart_printf("NBYTES: %d\n", TCD_NBYTES(channel));
    uart_printf("SLAST: 0x%08X\n", TCD_SLAST(channel));
    uart_printf("DADDR: 0x%08X\n", TCD_DADDR(channel));
    uart_printf("DOFF:  0x%04X\n", TCD_DOFF(channel));
    uart_printf("CITER: %d\n", TCD_CITER(channel));
    uart_printf("DLASTSGA: 0x%08X\n", TCD_DLASTSGA(channel));
    uart_printf("CSR:   0x%04X\n", TCD_CSR(channel));
    uart_printf("BITER: %d\n", TCD_BITER(channel));
    uart_printf("CH_CSR: 0x%08X\n", CH_CSR(channel));
    uart_printf("========================\n");
}

// Reset DMA channel completely
void dma_reset_channel(uint8_t channel) {
    // Stop the channel
    CH_CSR(channel) = 0;
    
    // Clear all TCD registers
    TCD_SADDR(channel) = 0;
    TCD_SOFF(channel) = 0;
    TCD_ATTR(channel) = 0;
    TCD_NBYTES(channel) = 0;
    TCD_SLAST(channel) = 0;
    TCD_DADDR(channel) = 0;
    TCD_DOFF(channel) = 0;
    TCD_CITER(channel) = 0;
    TCD_DLASTSGA(channel) = 0;
    TCD_CSR(channel) = 0;
    TCD_BITER(channel) = 0;
    
    uart_printf("DMA Channel %d reset complete\n", channel);
}

bool dma_uart_rx_single_byte(uint8_t *buffer, size_t position) {
    if (dma_is_channel_busy(DMA_CHANNEL_UART_RX) || buffer == NULL) {
        uart_printf("DMA RX channel busy or invalid buffer\n");
        return false;
    }

    // Reset DMA channel
    CH_CSR(DMA_CHANNEL_UART_RX) = 0;

    // Configure TCD for single byte transfer from UART to buffer
    TCD_SADDR(DMA_CHANNEL_UART_RX)    = UART_DATA_REG;             // Source: UART DATA register
    TCD_SOFF(DMA_CHANNEL_UART_RX)     = 0;                         // Source offset: 0 (same register)
    TCD_ATTR(DMA_CHANNEL_UART_RX)     = (0 << 8) | 0;             // 8-bit transfers
    TCD_NBYTES(DMA_CHANNEL_UART_RX)   = 1;                         // 1 byte per transfer
    TCD_SLAST(DMA_CHANNEL_UART_RX)    = 0;                         // No source adjustment
    
    TCD_DADDR(DMA_CHANNEL_UART_RX)    = (uint32_t)&buffer[position]; // Destination: specific buffer position
    TCD_DOFF(DMA_CHANNEL_UART_RX)     = 0;                         // No destination offset (single position)
    TCD_DLASTSGA(DMA_CHANNEL_UART_RX) = 0;                         // No destination adjustment
    
    TCD_CITER(DMA_CHANNEL_UART_RX)    = 1;                         // 1 iteration
    TCD_BITER(DMA_CHANNEL_UART_RX)    = 1;                         // 1 iteration
    TCD_CSR(DMA_CHANNEL_UART_RX)      = (1 << 1);                 // Enable interrupt on completion

    // Start DMA transfer
    CH_CSR(DMA_CHANNEL_UART_RX) = 1;  // Set START bit

    // Wait for completion
    dma_wait_for_completion(DMA_CHANNEL_UART_RX, 100);

    // Check if completed successfully and clear DONE bit
    if (CH_CSR(DMA_CHANNEL_UART_RX) & (1 << 1)) {
        CH_CSR(DMA_CHANNEL_UART_RX) |= (1 << 1);  // Clear DONE bit
        return true;
    } else {
        uart_printf("DMA RX single byte transfer timeout\n");
        return false;
    }
}