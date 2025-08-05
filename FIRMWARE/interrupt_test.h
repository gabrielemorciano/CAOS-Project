#ifndef INTERRUPT_TEST_H
#define INTERRUPT_TEST_H

#include <stdint.h>
#include <stdbool.h>

// Global interrupt counters
extern volatile uint32_t dma_interrupt_count[4];
extern volatile uint32_t uart_interrupt_count;
extern volatile bool interrupt_test_running;

// NVIC (Nested Vectored Interrupt Controller) registers for enabling interrupts
#define NVIC_ISER0  (*(volatile uint32_t*)0xE000E100)  // Interrupt Set Enable Register 0
#define NVIC_ISER1  (*(volatile uint32_t*)0xE000E104)  // Interrupt Set Enable Register 1
#define NVIC_ISER2  (*(volatile uint32_t*)0xE000E108)  // Interrupt Set Enable Register 2
#define NVIC_ISER3  (*(volatile uint32_t*)0xE000E10C)  // Interrupt Set Enable Register 3
#define NVIC_ISER4  (*(volatile uint32_t*)0xE000E110)  // Interrupt Set Enable Register 4

#define NVIC_ICER0  (*(volatile uint32_t*)0xE000E180)  // Interrupt Clear Enable Register 0
#define NVIC_ICER1  (*(volatile uint32_t*)0xE000E184)  // Interrupt Clear Enable Register 1
#define NVIC_ICER2  (*(volatile uint32_t*)0xE000E188)  // Interrupt Clear Enable Register 2
#define NVIC_ICER3  (*(volatile uint32_t*)0xE000E18C)  // Interrupt Clear Enable Register 3
#define NVIC_ICER4  (*(volatile uint32_t*)0xE000E190)  // Interrupt Clear Enable Register 4

// IRQ Numbers for S32K3X8
#define DMA_CH0_IRQn    4   // DMA Channel 0
#define DMA_CH1_IRQn    5   // DMA Channel 1
#define DMA_CH2_IRQn    6   // DMA Channel 2
#define DMA_CH3_IRQn    7   // DMA Channel 3
#define LPUART0_IRQn    141 // LPUART0

// Macros for enabling/disabling specific interrupts
#define NVIC_EnableIRQ(IRQn) do { \
    if (IRQn < 32) NVIC_ISER0 |= (1U << (IRQn)); \
    else if (IRQn < 64) NVIC_ISER1 |= (1U << (IRQn - 32)); \
    else if (IRQn < 96) NVIC_ISER2 |= (1U << (IRQn - 64)); \
    else if (IRQn < 128) NVIC_ISER3 |= (1U << (IRQn - 96)); \
    else if (IRQn < 160) NVIC_ISER4 |= (1U << (IRQn - 128)); \
} while(0)

#define NVIC_DisableIRQ(IRQn) do { \
    if (IRQn < 32) NVIC_ICER0 |= (1U << (IRQn)); \
    else if (IRQn < 64) NVIC_ICER1 |= (1U << (IRQn - 32)); \
    else if (IRQn < 96) NVIC_ICER2 |= (1U << (IRQn - 64)); \
    else if (IRQn < 128) NVIC_ICER3 |= (1U << (IRQn - 96)); \
    else if (IRQn < 160) NVIC_ICER4 |= (1U << (IRQn - 128)); \
} while(0)

// Function prototypes
void interrupt_system_init(void);
void interrupt_system_enable(void);
void interrupt_system_disable(void);
void print_interrupt_status(void);

// Inline function to enable all system interrupts
static inline void interrupt_system_init(void) {
    // Enable DMA channel interrupts
    NVIC_EnableIRQ(DMA_CH0_IRQn);
    NVIC_EnableIRQ(DMA_CH1_IRQn);
    NVIC_EnableIRQ(DMA_CH2_IRQn);
    NVIC_EnableIRQ(DMA_CH3_IRQn);
    
    // Enable UART interrupt
    NVIC_EnableIRQ(LPUART0_IRQn);
    
    // Enable global interrupts
    __asm volatile ("cpsie i" : : : "memory");
}

static inline void interrupt_system_enable(void) {
    __asm volatile ("cpsie i" : : : "memory");
}

static inline void interrupt_system_disable(void) {
    __asm volatile ("cpsid i" : : : "memory");
}

#endif /* INTERRUPT_TEST_H */