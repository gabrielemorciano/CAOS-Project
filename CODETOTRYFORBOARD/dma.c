#include <stdint.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include "dma.h"
#include "uart.h"

uint32_t src_buffer[4] = { 1, 2, 3, 4 };
uint32_t dst_buffer[4] = { 0 };

void dma_test_transfer(void)
{
    uart_printf("Starting DMA transfer\n");

    uart_printf("src_buffer: %d, %d, %d, %d\n",
                src_buffer[0],
                src_buffer[1],
                src_buffer[2],
                src_buffer[3]);

    uart_printf("dst_buffer before transfer: %d, %d, %d, %d\n",
                dst_buffer[0],
                dst_buffer[1],
                dst_buffer[2],
                dst_buffer[3]);

    // Set up the DMA
    TCD_CH0_SADDR = (uint32_t)src_buffer;
    uart_printf("TCD_CH0_SADDR: 0x%08lx\n", (unsigned long)TCD_CH0_SADDR);
    TCD_CH0_DADDR = (uint32_t)dst_buffer;
    uart_printf("TCD_CH0_DADDR: 0x%08lx\n", (unsigned long)TCD_CH0_DADDR);
    TCD_CH0_NBYTES = sizeof(src_buffer);
    uart_printf("TCD_CH0_NBYTES: %lu\n", (unsigned long)TCD_CH0_NBYTES);
    TCD_CH0_CITER = 1;
    TCD_CH0_BITER = 1;
    TCD_CH0_CSR = (1 << 1); // INTMAJOR
    uart_printf("TCD_CH0_CSR before start: 0x%04x\n", TCD_CH0_CSR);

    CH0_CSR = 1; // START
    uart_printf("CH0_CSR after start: 0x%08lx\n", (unsigned long)CH0_CSR);

    TickType_t timeout = xTaskGetTickCount() + pdMS_TO_TICKS(1000);
    while (!(CH0_CSR & (1 << 1))) {
        if (xTaskGetTickCount() >= timeout) {
            uart_printf("DMA Timeout\n");
            uart_printf("CH0_CSR: 0x%08lx\n", (unsigned long)CH0_CSR);
            break;
        }
        vTaskDelay(1);
    }

    uart_printf("dst_buffer after transfer: %lu, %lu, %lu, %lu\n",
                (unsigned long)dst_buffer[0],
                (unsigned long)dst_buffer[1],
                (unsigned long)dst_buffer[2],
                (unsigned long)dst_buffer[3]);
}