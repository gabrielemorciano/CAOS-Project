#ifndef DMA_H
#define DMA_H

#include <stdint.h>

#define EDMA_BASE       0x4020C000
#define TCD_CH0_SADDR   (*(volatile uint32_t *)(EDMA_BASE + 0x1000))
#define TCD_CH0_DADDR   (*(volatile uint32_t *)(EDMA_BASE + 0x1008))
#define TCD_CH0_NBYTES  (*(volatile uint32_t *)(EDMA_BASE + 0x1010))
#define TCD_CH0_CITER   (*(volatile uint16_t *)(EDMA_BASE + 0x1018))
#define TCD_CH0_BITER   (*(volatile uint16_t *)(EDMA_BASE + 0x1020))
#define TCD_CH0_CSR     (*(volatile uint16_t *)(EDMA_BASE + 0x1024))

#define CH0_CSR         (*(volatile uint32_t *)(EDMA_BASE + 0x100))
extern uint32_t src_buffer[4];
extern uint32_t dst_buffer[4];

void dma_test_transfer(void);


#endif /* DMA_H */