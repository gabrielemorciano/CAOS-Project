/*
 * interrupt_handlers.c - Real Interrupt Service Routines
 * 
 * This file contains the actual interrupt handlers that should be called
 * from the vector table. These connect to the monitoring functions in main.c
 */

#include <stdint.h>
#include "uart.h"
#include "dma.h"

// External functions from enhanced main.c
extern void dma_channel0_interrupt_handler(void);
extern void dma_channel1_interrupt_handler(void);
extern void dma_channel2_interrupt_handler(void);
extern void uart_interrupt_handler(void);

// **ACTUAL INTERRUPT SERVICE ROUTINES**
// These should be referenced in the vector table

/**
 * DMA Channel 0 ISR (IRQ 4)
 * Called when DMA Channel 0 (Memory-to-Memory) completes transfer
 */
void DMA_CH0_IRQHandler(void) __attribute__((interrupt));
void DMA_CH0_IRQHandler(void) {
    // Call the monitoring handler
    dma_channel0_interrupt_handler();
}

/**
 * DMA Channel 1 ISR (IRQ 5) 
 * Called when DMA Channel 1 (UART TX) completes transfer
 */
void DMA_CH1_IRQHandler(void) __attribute__((interrupt));
void DMA_CH1_IRQHandler(void) {
    // Call the monitoring handler
    dma_channel1_interrupt_handler();
}

/**
 * DMA Channel 2 ISR (IRQ 6)
 * Called when DMA Channel 2 (UART RX) completes transfer
 */
void DMA_CH2_IRQHandler(void) __attribute__((interrupt));
void DMA_CH2_IRQHandler(void) {
    // Call the monitoring handler  
    dma_channel2_interrupt_handler();
}

/**
 * DMA Channel 3 ISR (IRQ 7)
 * Reserved for future use
 */
void DMA_CH3_IRQHandler(void) __attribute__((interrupt));
void DMA_CH3_IRQHandler(void) {
    // Clear any pending flags
    if (CH_CSR(3) & (1 << 1)) {
        CH_CSR(3) |= (1 << 1);  // Clear DONE bit
    }
}

/**
 * LPUART0 ISR (IRQ 141)
 * Called for UART transmission complete, receive data ready, etc.
 */
void LPUART0_IRQHandler(void) __attribute__((interrupt));
void LPUART0_IRQHandler(void) {
    // Call the monitoring handler
    uart_interrupt_handler();
}

/**
 * Generic handler for monitoring interrupt enable/disable
 */
void enable_interrupt_monitoring(void) {
    // Enable interrupts in NVIC would go here
    // For QEMU simulation, we'll rely on the polling and simulation
    uart_printf("Interrupt monitoring enabled\n");
}

void disable_interrupt_monitoring(void) {
    uart_printf("Interrupt monitoring disabled\n");
}