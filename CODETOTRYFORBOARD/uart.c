#include "uart.h"
#include <stdio.h>

// Initialize UART
void uart_init(uint32_t baudrate) {
    *(volatile uint32_t *)UART_BAUD_REG = baudrate; // Set baud rate
    *(volatile uint32_t *)UART_CTRL_REG = UART_CTRL_INTERRUPT_ENABLE; // Enable UART interrupts
}

// Send a single character over UART
void uart_send_char(char c) {
    volatile uint32_t *status_reg = (uint32_t *)UART_STAT_REG;
    volatile uint32_t *data_reg = (uint32_t *)UART_DATA_REG;

    // **Wait for TX Complete**
    while (!(*status_reg & UART_STATUS_TX_COMPLETE));

    // **Clear TX Complete Flag by Writing to Status Register**
    *status_reg = *status_reg & ~UART_STATUS_TX_COMPLETE;

    // **Write character to UART**
    *data_reg = (uint32_t)c;

    // **Ensure TX Complete is checked again**
    while (!(*status_reg & UART_STATUS_TX_COMPLETE));
}


// Send formatted text over UART
void uart_printf(const char *format, ...) {
    char buffer[256]; // Increase buffer size if needed
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    for (char *ptr = buffer; *ptr != '\0'; ptr++) {
        uart_send_char(*ptr);
    }
}
