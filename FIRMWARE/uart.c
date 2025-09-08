#include "uart.h"


// Track DMA activity flags (shared with uart.h via extern)
volatile bool dma_tx_active = false;
volatile bool dma_rx_active = false;

// Initialize UART registers
void uart_init(uint32_t baudrate) {
    // Set baud rate
    *(volatile uint32_t *)UART_BAUD_REG = baudrate; 
    // Enable UART interrupts
    *(volatile uint32_t *)UART_CTRL_REG = UART_CTRL_INTERRUPT_ENABLE; 
}

// Write a byte to the UART's simulation RX register (QEMU will treat it as received data)
void uart_mmio_sim_rx(uint8_t byte) {
    *(volatile uint32_t *)UART_SIMRX_REG = byte;
}

// Send a single character (blocking until TX register is ready)
void uart_send_char(char c) {
    // Pointer to status register
    volatile uint32_t *status_reg = (uint32_t *)UART_STAT_REG; 
    // Pointer to data register
    volatile uint32_t *data_reg = (uint32_t *)UART_DATA_REG;
    
    // Wait until the TX register is empty
    while (!(*status_reg & LPUART_STATUS_TDRE)); 
    
    // Write the character into the TX register
    *data_reg = (uint32_t)c;
    
}

// Send formatted text over UART
void uart_printf(const char *format, ...) {
    // Temp buffer for formatted string
    char buffer[1024]; 
    va_list args; 
    
    // Initialize argument list
    va_start(args, format); 
    // Format string into buffer
    vsnprintf(buffer, sizeof(buffer), format, args); 
    // Clean up variable arguments
    va_end(args); 
    
    // Send the string one char at a time
    for (char *ptr = buffer; *ptr != '\0'; ptr++) {
        uart_send_char(*ptr); 
    }
}

// Start UART TX via DMA
bool uart_send_dma(uint8_t *data, uint16_t length) {
    if (dma_tx_active || data == NULL || length == 0) {
        // Reject if busy or invalid
        return false;
    }

    dma_tx_active = true;

    // Configure DMA to transfer 'data' to UART TX register
    bool success = dma_uart_tx_transfer((uint32_t)data, length);
    
    if (!success) {
        dma_tx_active = false;
        uart_printf("UART DMA TX: Failed to start transfer\n");
    }
    // Note: When DMA finishes, dma_uart_tx_complete() will clear dma_tx_active
    return success;
}

// Start UART RX via DMA
bool uart_receive_dma(uint8_t *buffer, uint16_t length) {
    if (dma_rx_active || buffer == NULL || length == 0) {
        // Reject if busy or invalid
        return false;
    }

    dma_rx_active = true;

    // Enable RX DMA mode in UART control register
    volatile uint32_t *uart_ctrl = (volatile uint32_t *)UART_CTRL_REG;
    *uart_ctrl |= LPUART_CTRL_DMA_RX_EN;
    
    // Configure DMA to transfer from UART RX register to 'buffer'
    bool success = dma_uart_rx_transfer(UART_DATA_REG, (uint32_t)buffer, length);
    
    if (!success) {
        dma_rx_active = false;

    } 
    
    return success;
}

// Inject an RX byte into the UART via SIMRX register and allow QEMU to process it
void uart_simulate_rx_byte(uint8_t data) {
    uart_printf("Injecting RX byte via SIMRX: 0x%02X ('%c')\n",
                data, (data >= 32 && data <= 126) ? data : '?');

    volatile uint32_t *simrx = (volatile uint32_t *)UART_SIMRX_REG;
    // Write to SIMRX (QEMU will call lpuart_simulate_rx_data())
    *simrx = data;

    // Short delay to let emulation process the injected byte
    vTaskDelay(pdMS_TO_TICKS(1));
}

// Callback from DMA ISR when TX completes
void dma_uart_tx_complete(void) {
    dma_tx_active = false;
    uart_printf("\nDMA TX complete\n");
}

// Callback from DMA ISR when RX completes
void dma_uart_rx_complete(void) {
    dma_rx_active = false;
    uart_printf("DMA RX complete\n");
}