#ifndef DMA_H
#define DMA_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h> 

// Base addresses for EDMA controller
#define EDMA_BASE 0x4020C000U
#define TCD_BASE 0x40210000U

// EDMA Channel Control Status Registers
#define CH0_CSR (*(volatile uint32_t *)(EDMA_BASE + 0x100)) // Channel 0 (memory-to-memory)
#define CH1_CSR (*(volatile uint32_t *)(EDMA_BASE + 0x104)) // Channel 1 (UART TX)
#define CH2_CSR (*(volatile uint32_t *)(EDMA_BASE + 0x108)) // Channel 2 (UART RX)

// TCD registers helper macros - calculate offset for any channel
#define TCD_CHANNEL_OFFSET(ch) (ch * 0x40)

// TCD Register definitions with proper volatile casting
#define TCD_SADDR(ch)    (*(volatile uint32_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x00))
#define TCD_SOFF(ch)     (*(volatile uint16_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x04))
#define TCD_ATTR(ch)     (*(volatile uint16_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x06))
#define TCD_NBYTES(ch)   (*(volatile uint32_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x08))
#define TCD_SLAST(ch)    (*(volatile uint32_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x0C))
#define TCD_DADDR(ch)    (*(volatile uint32_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x10))
#define TCD_DOFF(ch)     (*(volatile uint16_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x14))
#define TCD_CITER(ch)    (*(volatile uint16_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x16))
#define TCD_DLASTSGA(ch) (*(volatile uint32_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x18))
#define TCD_CSR(ch)      (*(volatile uint16_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x1C))
#define TCD_BITER(ch)    (*(volatile uint16_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x1E))

// Channel Control Status Register helper
#define CH_CSR(ch) (*(volatile uint32_t *)(EDMA_BASE + 0x100 + (ch * 4)))

// DMA Channels
#define DMA_CHANNEL_MEM2MEM 0 // Memory to Memory
#define DMA_CHANNEL_UART_TX 1 // UART Transmit
#define DMA_CHANNEL_UART_RX 2 // UART Receive

// Global buffers for memory-to-memory DMA test
extern uint32_t src_buffer[8];
extern uint32_t dst_buffer[8];

// Function prototypes
void dma_test_transfer(void);
bool dma_uart_tx_transfer(uint32_t src_addr, uint32_t dst_addr, uint16_t length);
bool dma_uart_rx_transfer(uint32_t src_addr, uint32_t dst_addr, uint16_t length);
bool dma_is_channel_busy(uint8_t channel);
void dma_wait_for_completion(uint8_t channel, uint32_t timeout_ms);
bool dma_uart_rx_single_byte(uint8_t *buffer, size_t position);

// Debug functions
void dma_print_tcd_config(uint8_t channel);
void dma_reset_channel(uint8_t channel);

#endif /* DMA_H */