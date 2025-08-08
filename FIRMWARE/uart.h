#ifndef UART_H
#define UART_H

#include <stdint.h>
#include <stdarg.h>
#include <stdbool.h>

#define UART_BASE_ADDR  0x40328000  // Base address for UART0
#define UART_BAUD_REG   (UART_BASE_ADDR + 0x10)
#define UART_CTRL_REG   (UART_BASE_ADDR + 0x18)
#define UART_STAT_REG   (UART_BASE_ADDR + 0x14)
#define UART_DATA_REG   (UART_BASE_ADDR + 0x1C)
#define UART_SIMRX_REG  (UART_BASE_ADDR + 0x20)  

#define UART_STATUS_TX_COMPLETE (1 << 23)
#define UART_CTRL_INTERRUPT_ENABLE (1 << 22)
#define LPUART_CTRL_DMA_RX_EN (1 << 25) 
#define LPUART_CTRL_LOOPBACK  (1u << 26)

extern volatile bool dma_tx_active;
extern volatile bool dma_rx_active;

// Function prototypes
void uart_init(uint32_t baudrate);
void uart_send_char(char c);
void uart_printf(const char *format, ...);

// DMA support using real EDMA
bool uart_send_dma(uint8_t *data, uint16_t length);
bool uart_receive_dma(uint8_t *buffer, uint16_t length);
void dma_uart_tx_complete(void);
void dma_uart_rx_complete(void);
void uart_simulate_rx_byte(uint8_t data);

void uart_mmio_sim_rx(uint8_t byte);


#endif /* UART_H */
