#include "uart.h"
#include "dma.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"

static volatile bool dma_tx_active = false;
static volatile bool dma_rx_active = false;

// Initialize UART 
void uart_init(uint32_t baudrate) {
    *(volatile uint32_t *)UART_BAUD_REG = baudrate; // Set baud rate
    *(volatile uint32_t *)UART_CTRL_REG = UART_CTRL_INTERRUPT_ENABLE; // Enable UART interrupts
}

// Send a single character over UART 
void uart_send_char(char c) {
    volatile uint32_t *status_reg = (uint32_t *)UART_STAT_REG; // Pointer to UART status register
    volatile uint32_t *data_reg = (uint32_t *)UART_DATA_REG; // Pointer to UART data register
    
    // Wait for TX Complete
    while (!(*status_reg & UART_STATUS_TX_COMPLETE)); // Wait until transmit complete flag is set
    
    // Clear TX Complete Flag by Writing to Status Register
    *status_reg = *status_reg & ~UART_STATUS_TX_COMPLETE; // Clear TX complete flag
    
    // Write character to UART
    *data_reg = (uint32_t)c;
    
    while (!(*status_reg & UART_STATUS_TX_COMPLETE)); // Wait again for TX complete
}

// Send formatted text over UART 
void uart_printf(const char *format, ...) {
    char buffer[1024]; // Temporary buffer to hold formatted string
    va_list args; // Declare variable argument list
    
    va_start(args, format); // Initialize argument list
    vsnprintf(buffer, sizeof(buffer), format, args); // Format string into buffer
    va_end(args); // Clean up variable arguments
    
    for (char *ptr = buffer; *ptr != '\0'; ptr++) {
        uart_send_char(*ptr); // Send each character one by one over UART
    }
}

// UART TX using DMA 
bool uart_send_dma(uint8_t *data, uint16_t length) {
    if (dma_tx_active || data == NULL || length == 0) {
        uart_printf("UART DMA TX rejected: active=%d, data=%p, length=%d\n", 
                   dma_tx_active, data, length);
        return false;
    }

    uart_printf("UART DMA TX: Starting transfer of %d bytes from 0x%08X to 0x%08X\n", 
               length, (uint32_t)data, UART_DATA_REG);

    dma_tx_active = true;
    
    // Use DMA transfer function
    bool success = dma_uart_tx_transfer((uint32_t)data, UART_DATA_REG, length);
    
    if (!success) {
        uart_printf("UART DMA TX: Transfer failed\n");
        dma_tx_active = false; // If it fails, deactivate immediately
    } else {
        uart_printf("UART DMA TX: Transfer initiated successfully\n");
        // Wait a bit for the transfer to complete before marking as inactive
        vTaskDelay(pdMS_TO_TICKS(10)); // Small delay to allow transfer completion
        dma_tx_active = false;
    }
    
    return success;
}

// UART RX using DMA
void uart_receive_dma(uint8_t *buffer, uint16_t length) {
    if (dma_rx_active || buffer == NULL || length == 0) {
        uart_printf("UART DMA RX rejected: active=%d, buffer=%p, length=%d\n", 
                   dma_rx_active, buffer, length);
        return;
    }

    uart_printf("UART DMA RX: Starting transfer of %d bytes from 0x%08X to 0x%08X\n", 
               length, UART_DATA_REG, (uint32_t)buffer);

    dma_rx_active = true;
    
    // Use DMA transfer function
    bool success = dma_uart_rx_transfer(UART_DATA_REG, (uint32_t)buffer, length);
    
    if (!success) {
        uart_printf("UART DMA RX: Transfer failed to start\n");
        dma_rx_active = false; // If it fails, deactivate immediately
    } else {
        uart_printf("UART DMA RX: Transfer initiated successfully\n");
    }
}

// Status and completion functions
bool uart_dma_tx_in_progress(void) {
    bool busy = dma_tx_active || dma_is_channel_busy(DMA_CHANNEL_UART_TX);
    uart_printf("UART TX in progress check: active=%d, channel_busy=%d, result=%d\n", 
               dma_tx_active, dma_is_channel_busy(DMA_CHANNEL_UART_TX), busy);
    return busy;
}

bool uart_dma_rx_in_progress(void) {
    bool busy = dma_rx_active || dma_is_channel_busy(DMA_CHANNEL_UART_RX);
    uart_printf("UART RX in progress check: active=%d, channel_busy=%d, result=%d\n", 
               dma_rx_active, dma_is_channel_busy(DMA_CHANNEL_UART_RX), busy);
    return busy;
}

void uart_dma_tx_complete(void) {
    uart_printf("UART DMA TX marked as complete\n");
    dma_tx_active = false;
}

void uart_dma_rx_complete(void) {
    uart_printf("UART DMA RX marked as complete\n");
    dma_rx_active = false;
}