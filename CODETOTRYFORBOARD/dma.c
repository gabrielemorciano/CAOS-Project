#include "FreeRTOS.h"
#include "task.h"
#include "dma.h"
#include "uart.h"
#include <string.h>


void dma_test_transfer(void)
{
    uart_printf("Starting DMA transfer\n");

    uart_printf("src_buffer: %d, %d, %d, %d\n",
                src_buffer[0], src_buffer[1], src_buffer[2], src_buffer[3]);

    uart_printf("dst_buffer before transfer: %d, %d, %d, %d\n",
                dst_buffer[0], dst_buffer[1], dst_buffer[2], dst_buffer[3]);

    // Configure TCD for channel 0
    TCD0_SADDR    = (uint32_t)src_buffer;
    TCD0_SOFF     = 0;
    TCD0_ATTR     = 0;
    TCD0_NBYTES   = sizeof(src_buffer); // 16 bytes
    TCD0_SLAST    = 0;
    TCD0_DADDR    = (uint32_t)dst_buffer;
    TCD0_DOFF     = 0;
    TCD0_CITER    = 1;
    TCD0_DLASTSGA = 0;
    TCD0_CSR      = (1 << 1);  // INTMAJOR
    TCD0_BITER    = 1;

    // Start transfer
    CH0_CSR = 1;  // START

    // Wait for DMA completion
    TickType_t timeout = xTaskGetTickCount() + pdMS_TO_TICKS(1000);
    while (!(CH0_CSR & (1 << 1))) {
        if (xTaskGetTickCount() >= timeout) {
            uart_printf("DMA Timeout\n");
            break;
        }
        vTaskDelay(1);
    }

    uart_printf("dst_buffer after transfer: %lu, %lu, %lu, %lu, %lu, %lu, %lu, %lu\n",
                dst_buffer[0], dst_buffer[1], dst_buffer[2], dst_buffer[3], dst_buffer[4], dst_buffer[5], dst_buffer[6], dst_buffer[7]);
}
