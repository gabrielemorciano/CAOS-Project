#ifndef DMA_H
#define DMA_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h> 
#include "uart.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdint.h>

// Base address of the eDMA controller register block
#define EDMA_BASE 0x4020C000U
// Base address of the Transfer Control Descriptors (TCD) in memory
#define TCD_BASE 0x40210000U

// Direct definitions for specific Channel Control Status Registers
// Channel 0: memory-to-memory transfer
#define CH0_CSR (*(volatile uint32_t *)(EDMA_BASE + 0x100)) 
// Channel 1: UART transmit
#define CH1_CSR (*(volatile uint32_t *)(EDMA_BASE + 0x104))
// Channel 2: UART receive
#define CH2_CSR (*(volatile uint32_t *)(EDMA_BASE + 0x108)) 

// Macro to calculate the memory offset of a TCD for a given channel
#define TCD_CHANNEL_OFFSET(ch) (ch * 0x40)  // Each TCD block is 0x40 bytes

// Macros to access TCD registers for any DMA channel (volatile to prevent compiler optimization)
// Source address
#define TCD_SADDR(ch)    (*(volatile uint32_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x00))
// Source offset
#define TCD_SOFF(ch)     (*(volatile uint16_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x04))
// Transfer attributes (source/dest size)
#define TCD_ATTR(ch)     (*(volatile uint16_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x06))
// Bytes per minor loop
#define TCD_NBYTES(ch)   (*(volatile uint32_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x08))
// Adjustment to SADDR after major loop
#define TCD_SLAST(ch)    (*(volatile uint32_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x0C))
// Destination address
#define TCD_DADDR(ch)    (*(volatile uint32_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x10))
// Destination offset
#define TCD_DOFF(ch)     (*(volatile uint16_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x14))
// Current iteration count
#define TCD_CITER(ch)    (*(volatile uint16_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x16))
// Adjustment to DADDR after major loop
#define TCD_DLASTSGA(ch) (*(volatile uint32_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x18))
// Channel control/status
#define TCD_CSR(ch)      (*(volatile uint16_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x1C))
// Starting iteration count
#define TCD_BITER(ch)    (*(volatile uint16_t *)(TCD_BASE + TCD_CHANNEL_OFFSET(ch) + 0x1E))

// Helper macro to access a generic Channel Control Status Register by channel number
#define CH_CSR(ch) (*(volatile uint32_t *)(EDMA_BASE + 0x100 + (ch * 4)))

// DMA Channels
#define DMA_CHANNEL_MEM2MEM 0 // Memory to Memory
#define DMA_CHANNEL_UART_TX 1 // UART Transmit
#define DMA_CHANNEL_UART_RX 2 // UART Receive

// External buffers used for testing memory-to-memory DMA transfers
extern uint32_t src_buffer[8];
extern uint32_t dst_buffer[8];

// Function prototypes for DMA operations
void dma_test_transfer(void);
bool dma_uart_tx_transfer(uint32_t src_addr, uint16_t length);
bool dma_uart_rx_transfer(uint32_t src_addr, uint32_t dst_addr, uint16_t length);
bool dma_is_channel_busy(uint8_t channel);
void dma_wait_for_completion(uint8_t channel, uint32_t timeout_ms);
bool dma_uart_rx_single_byte(uint8_t *buffer, size_t position);

// Debugging helpers
void dma_print_tcd_config(uint8_t channel);
void dma_reset_channel(uint8_t channel);

#endif /* DMA_H */