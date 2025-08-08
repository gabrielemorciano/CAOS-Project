#include "uart.h"
#include "dma.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"

volatile bool dma_tx_active = false;
volatile bool dma_rx_active = false;

// Initialize UART 
void uart_init(uint32_t baudrate) {
    *(volatile uint32_t *)UART_BAUD_REG = baudrate; // Set baud rate
    *(volatile uint32_t *)UART_CTRL_REG = UART_CTRL_INTERRUPT_ENABLE; // Enable UART interrupts
}

void uart_mmio_sim_rx(uint8_t byte) {
    *(volatile uint32_t *)(UART_BASE_ADDR + (UART_SIMRX_REG - UART_BASE_ADDR)) = byte;
}

// Send a single character over UART 
void uart_send_char(char c) {
    volatile uint32_t *status_reg = (uint32_t *)UART_STAT_REG; // Pointer to UART status register
    volatile uint32_t *data_reg = (uint32_t *)UART_DATA_REG; // Pointer to UART data register
    
    // Wait for TX Complete
    while (!(*status_reg & UART_STATUS_TX_COMPLETE)); // Wait until transmit complete flag is set
    
    // Write character to UART
    *data_reg = (uint32_t)c;
    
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

    uart_printf("UART DMA TX: Starting transfer of %d bytes\n", length);
    dma_tx_active = true;

    // Configure DMA for UART TX
    bool success = dma_uart_tx_transfer((uint32_t)data, UART_DATA_REG, length);
    
    if (!success) {
        dma_tx_active = false;
        uart_printf("UART DMA TX: Failed to start transfer\n");
    }
    // Else: Let the DMA ISR set `dma_tx_active = false` when done
    return success;
}

// UART RX using DMA
bool uart_receive_dma(uint8_t *buffer, uint16_t length) {
    if (dma_rx_active || buffer == NULL || length == 0) {
        uart_printf("UART DMA RX rejected: active=%d, buffer=%p, length=%d\n", 
                   dma_rx_active, buffer, length);
        return false;
    }

    uart_printf("UART DMA RX: Starting transfer of %d bytes\n", length);
    dma_rx_active = true;

    // Enable RX DMA in UART control register (if you have access to it)
    // This would typically be:
    // *(volatile uint32_t *)UART_CTRL_REG |= LPUART_CTRL_DMA_RX_EN;

    volatile uint32_t *uart_ctrl = (volatile uint32_t *)UART_CTRL_REG;
    *uart_ctrl |= LPUART_CTRL_DMA_RX_EN;
    
    // Configure DMA for UART RX
    bool success = dma_uart_rx_transfer(UART_DATA_REG, (uint32_t)buffer, length);
    
    if (!success) {
        dma_rx_active = false;
        uart_printf("UART DMA RX: Failed to start transfer\n");
    } else {
        uart_printf("UART DMA RX: Transfer configured successfully\n");
        uart_printf("  Source: UART_DATA_REG (0x%08X)\n", UART_DATA_REG);
        uart_printf("  Destination: buffer (0x%08X)\n", (uint32_t)buffer);
        uart_printf("  Length: %d bytes\n", length);
    }
    
    return success;
}

void uart_simulate_rx_byte(uint8_t data) {
    uart_printf("[UART SIM] Simulating RX byte: 0x%02X ('%c')\n",
                data, (data >= 32 && data <= 126) ? data : '?');

    volatile uint32_t *uart_ctrl_reg = (volatile uint32_t *)UART_CTRL_REG;
    volatile uint32_t *uart_data_reg = (volatile uint32_t *)UART_DATA_REG;

    /* 1) Enable temporary loopback so a write to DATA becomes an internal RX */
    *uart_ctrl_reg |= LPUART_CTRL_LOOPBACK;
    vTaskDelay(pdMS_TO_TICKS(1)); /* small delay to ensure CTRL is written */

    /* 2) Write the byte -> device will see TX and (because loopback on) will generate RX */
    *uart_data_reg = data;

    /* 3) allow the device-side loopback handler to run and set rx_data/RDRF */
    vTaskDelay(pdMS_TO_TICKS(2));

    /* 4) disable loopback (leave DMA_RX_EN as-is) */
    *uart_ctrl_reg &= ~LPUART_CTRL_LOOPBACK;

    uart_printf("[UART SIM] write->DATA done (loopback triggered)\n");

    /* 5) If firmware set dma_rx_active (i.e. TCD configured), explicitly request the DMA start.
       This avoids the race where EDMA would run *before* rx_data was set. */
    if (dma_rx_active) {
        uart_printf("[UART SIM] Forcing CH_CSR start for RX channel (guest-side trigger)\n");
        CH_CSR(DMA_CHANNEL_UART_RX) = 1; /* scrive START sul registro CH_CSR guest */
    }
}


// Called by DMA Channel 1 ISR when UART TX completes
void dma_uart_tx_complete(void) {
    dma_tx_active = false;
    uart_printf("\nDMA TX complete\n");
    // Optional: Notify a FreeRTOS task (e.g., via xSemaphoreGive)
}

// Called by DMA Channel 2 ISR when UART RX completes
void dma_uart_rx_complete(void) {
    dma_rx_active = false;
    uart_printf("DMA RX complete\n");
    // Optional: Notify a task that data is ready
}