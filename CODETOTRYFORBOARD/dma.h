#ifndef DMA_H
#define DMA_H

#include <stdint.h>

#define EDMA_BASE     0x4020C000U
#define TCD_BASE      0x40210000U

// EDMA Channel 0 Control Register
#define CH0_CSR       (*(volatile uint32_t *)(EDMA_BASE + 0x100))

// TCD0 offsets (each TCD is 0x40 bytes apart)
#define TCD0_SADDR    (*(volatile uint32_t *)(TCD_BASE + 0x00))
#define TCD0_SOFF     (*(volatile uint16_t *)(TCD_BASE + 0x04))
#define TCD0_ATTR     (*(volatile uint16_t *)(TCD_BASE + 0x06))
#define TCD0_NBYTES   (*(volatile uint32_t *)(TCD_BASE + 0x08))
#define TCD0_SLAST    (*(volatile uint32_t *)(TCD_BASE + 0x0C))
#define TCD0_DADDR    (*(volatile uint32_t *)(TCD_BASE + 0x10))
#define TCD0_DOFF     (*(volatile uint16_t *)(TCD_BASE + 0x14))
#define TCD0_CITER    (*(volatile uint16_t *)(TCD_BASE + 0x16))
#define TCD0_DLASTSGA (*(volatile uint32_t *)(TCD_BASE + 0x18))
#define TCD0_CSR      (*(volatile uint16_t *)(TCD_BASE + 0x1C))
#define TCD0_BITER    (*(volatile uint16_t *)(TCD_BASE + 0x1E))

extern uint32_t src_buffer[8];
extern uint32_t dst_buffer[8];

void dma_test_transfer(void);

#endif /* DMA_H */
