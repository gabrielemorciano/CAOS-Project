#ifndef UART_H
#define UART_H

#include <stdint.h>
#include <stdarg.h>
#include <stdbool.h>
#include "dma.h"
#include <stdio.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"

// Memory-mapped register base and offsets for UART0
// Base address of UART0 registers
#define UART_BASE_ADDR  0x40328000  
// Baud rate register address
#define UART_BAUD_REG   (UART_BASE_ADDR + 0x10)
// Control register address
#define UART_CTRL_REG   (UART_BASE_ADDR + 0x18)
// Status register address
#define UART_STAT_REG   (UART_BASE_ADDR + 0x14)
// Transmit/Receive data register address
#define UART_DATA_REG   (UART_BASE_ADDR + 0x1C)
// Simulation-only RX register (for injecting data from QEMU)
#define UART_SIMRX_REG  (UART_BASE_ADDR + 0x20)  

// Status and control bit definitions
// Transmit Data Register Empty flag
#define LPUART_STATUS_TDRE (1 << 23)
// Enable transmission complete interrupt
#define UART_CTRL_INTERRUPT_ENABLE (1 << 22)
// Enable DMA for RX
#define LPUART_CTRL_DMA_RX_EN (1 << 25) 
// Enable loopback mode (TX feeds RX)
#define LPUART_CTRL_LOOPBACK  (1u << 26)

// Flags indicating whether DMA transfers are currently active
// Set when TX DMA is in progress
extern volatile bool dma_tx_active;
// Set when RX DMA is in progress
extern volatile bool dma_rx_active;

// UART initialization and I/O
void uart_init(uint32_t baudrate);
void uart_send_char(char c);
void uart_printf(const char *format, ...);

// DMA-based UART transfer API
bool uart_send_dma(uint8_t *data, uint16_t length);
bool uart_receive_dma(uint8_t *buffer, uint16_t length);

// DMA completion callbacks (to be called from DMA ISR)
void dma_uart_tx_complete(void);
void dma_uart_rx_complete(void);

// Simulation helpers
void uart_simulate_rx_byte(uint8_t data);
void uart_mmio_sim_rx(uint8_t byte);

#endif /* UART_H */
