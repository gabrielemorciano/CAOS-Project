#include "dma.h"

// Perform a memory-to-memory DMA transfer test
void dma_test_transfer(void)
{
    uart_printf("Starting DMA transfer\n");

    // Determine the number of elements and their size
    // Total elements
    size_t num_elements = sizeof(src_buffer) / sizeof(src_buffer[0]);  
    // Size of each element (bytes)
    size_t element_size = sizeof(src_buffer[0]); 
    // Total transfer size in bytes  
    size_t total_bytes  = num_elements * element_size;  

    // Display initial source buffer contents
    uart_printf("src_buffer: ");
    for (size_t i = 0; i < num_elements; i++) {
        // Print each element in src_buffer
        uart_printf("%lu", src_buffer[i]);  
        if (i < num_elements - 1) uart_printf(", ");
    }
    uart_printf("\n");

    // Display initial destination buffer contents
    uart_printf("dst_buffer before transfer: ");  
    for (size_t i = 0; i < num_elements; i++) {
        // Print each element in dst_buffer
        uart_printf("%lu", dst_buffer[i]);  
        if (i < num_elements - 1) uart_printf(", ");
    }
    uart_printf("\n");

    // Reset channel before configuration
    CH_CSR(DMA_CHANNEL_MEM2MEM) = 0;  
    
    // Configure TCD for memory-to-memory transfer
    // Source address
    TCD_SADDR(DMA_CHANNEL_MEM2MEM)    = (uint32_t)src_buffer; 
    // Increment source per transfer  
    TCD_SOFF(DMA_CHANNEL_MEM2MEM)     = (int16_t)element_size;  
    // 32-bit source and destination
    TCD_ATTR(DMA_CHANNEL_MEM2MEM)     = (2 << 8) | 2;   
    // Bytes per minor loop
    TCD_NBYTES(DMA_CHANNEL_MEM2MEM)   = element_size;  
    // Rewind source pointer after transfer
    TCD_SLAST(DMA_CHANNEL_MEM2MEM)    = -(int32_t)total_bytes;  
    // Destination address
    TCD_DADDR(DMA_CHANNEL_MEM2MEM)    = (uint32_t)dst_buffer;  
    // Increment destination per transfer 
    TCD_DOFF(DMA_CHANNEL_MEM2MEM)     = (int16_t)element_size;  
    // Rewind destination pointer after transfer
    TCD_DLASTSGA(DMA_CHANNEL_MEM2MEM) = -(int32_t)total_bytes;  
    // Loop count
    TCD_CITER(DMA_CHANNEL_MEM2MEM)    = (uint16_t)num_elements; 
    // Initial loop count
    TCD_BITER(DMA_CHANNEL_MEM2MEM)    = (uint16_t)num_elements; 
    // Interrupt on completion
    TCD_CSR(DMA_CHANNEL_MEM2MEM)      = (1 << 1);  

    // Start the DMA transfer
    CH_CSR(DMA_CHANNEL_MEM2MEM) = 1;

    // If DONE bit is set, clear it
    if (CH_CSR(DMA_CHANNEL_MEM2MEM) & (1 << 1)) {
        CH_CSR(DMA_CHANNEL_MEM2MEM) |= (1 << 1);  
    }

    // Display final destination buffer contents
    uart_printf("dst_buffer after transfer: ");
    for (size_t i = 0; i < num_elements; i++) {
        // Print each element in dst_buffer
        uart_printf("%lu", dst_buffer[i]);  
        if (i < num_elements - 1) uart_printf(", ");
    }
    uart_printf("\n");
    // Debug print of the TCD configuration
    dma_print_tcd_config(DMA_CHANNEL_MEM2MEM);
}

// Configure and start a UART TX DMA transfer (memory -> UART)
bool dma_uart_tx_transfer(uint32_t src_addr, uint16_t length) {
    if (dma_is_channel_busy(DMA_CHANNEL_UART_TX) || length == 0) {
        uart_printf("DMA TX channel busy or invalid length\n");
        return false;
    }

    uart_printf("Starting UART DMA TX transfer of %d bytes\n", length);

    // Reset channel
    CH_CSR(DMA_CHANNEL_UART_TX) = 0;

    // Configure TCD for UART TX
    TCD_SADDR(DMA_CHANNEL_UART_TX)    = src_addr;               
    TCD_SOFF(DMA_CHANNEL_UART_TX)     = 1;  // Move by 1 byte              
    TCD_ATTR(DMA_CHANNEL_UART_TX)     = (0 << 8) | 0;   // 8-bit transfer      
    TCD_NBYTES(DMA_CHANNEL_UART_TX)   = 1;                      
    TCD_SLAST(DMA_CHANNEL_UART_TX)    = -(int32_t)length;       
    TCD_DADDR(DMA_CHANNEL_UART_TX)    = UART_DATA_REG;               
    TCD_DOFF(DMA_CHANNEL_UART_TX)     = 0;                      
    TCD_DLASTSGA(DMA_CHANNEL_UART_TX) = 0;                     
    TCD_CITER(DMA_CHANNEL_UART_TX)    = length;                
    TCD_BITER(DMA_CHANNEL_UART_TX)    = length;    
    // Interrupt on completion             
    TCD_CSR(DMA_CHANNEL_UART_TX)      = (1 << 1);              

    dma_print_tcd_config(DMA_CHANNEL_UART_TX);
    uart_printf("DMA TX transfer started\n");
    uart_printf("Waiting for DMA channel %d completion...\n", DMA_CHANNEL_UART_TX);

    // Start transfer
    CH_CSR(DMA_CHANNEL_UART_TX) = 1;

    return true;
}

// Configure and start a UART RX DMA transfer (UART -> memory)
bool dma_uart_rx_transfer(uint32_t src_addr, uint32_t dst_addr, uint16_t length) {
    if (dma_is_channel_busy(DMA_CHANNEL_UART_RX) || length == 0) {
        return false;
    }

    dma_reset_channel(DMA_CHANNEL_UART_RX);

    TCD_SADDR(DMA_CHANNEL_UART_RX) = src_addr;     
    TCD_SOFF(DMA_CHANNEL_UART_RX) = 0;             
    TCD_ATTR(DMA_CHANNEL_UART_RX) = (0 << 8) | 0;   // 8-bit transfer
    TCD_NBYTES(DMA_CHANNEL_UART_RX) = 1;         
    TCD_SLAST(DMA_CHANNEL_UART_RX) = 0;       
    TCD_DADDR(DMA_CHANNEL_UART_RX) = dst_addr;   
    TCD_DOFF(DMA_CHANNEL_UART_RX) = 1;          
    TCD_DLASTSGA(DMA_CHANNEL_UART_RX) = -(int32_t)length;  
    TCD_CITER(DMA_CHANNEL_UART_RX) = length;
    TCD_BITER(DMA_CHANNEL_UART_RX) = length;
    // Interrupt on completion
    TCD_CSR(DMA_CHANNEL_UART_RX) = (1 << 1);     

    return true;
}


// Return true if a channel's START bit is set
bool dma_is_channel_busy(uint8_t channel) {
    return (CH_CSR(channel) & 1) != 0; 
}

// Print all TCD register values for debugging
void dma_print_tcd_config(uint8_t channel) {
    uart_printf("=== TCD%d Configuration ===\n", channel);
    uart_printf("SADDR: 0x%08X\n", TCD_SADDR(channel));
    uart_printf("SOFF:  0x%04X\n", TCD_SOFF(channel));
    uart_printf("ATTR:  0x%04X\n", TCD_ATTR(channel));
    uart_printf("NBYTES: %d\n", TCD_NBYTES(channel));
    uart_printf("SLAST: 0x%08X\n", TCD_SLAST(channel));
    uart_printf("DADDR: 0x%08X\n", TCD_DADDR(channel));
    uart_printf("DOFF:  0x%04X\n", TCD_DOFF(channel));
    uart_printf("CITER: %d\n", TCD_CITER(channel));
    uart_printf("DLASTSGA: 0x%08X\n", TCD_DLASTSGA(channel));
    uart_printf("CSR:   0x%04X\n", TCD_CSR(channel));
    uart_printf("BITER: %d\n", TCD_BITER(channel));
    uart_printf("CH_CSR: 0x%08X\n", CH_CSR(channel));
    uart_printf("========================\n");
}

// Fully reset a DMA channel's configuration
void dma_reset_channel(uint8_t channel) {
    // Stop the channel
    CH_CSR(channel) = 0;
    
    // Clear TCD registers
    TCD_SADDR(channel) = 0;
    TCD_SOFF(channel) = 0;
    TCD_ATTR(channel) = 0;
    TCD_NBYTES(channel) = 0;
    TCD_SLAST(channel) = 0;
    TCD_DADDR(channel) = 0;
    TCD_DOFF(channel) = 0;
    TCD_CITER(channel) = 0;
    TCD_DLASTSGA(channel) = 0;
    TCD_CSR(channel) = 0;
    TCD_BITER(channel) = 0;
    
    uart_printf("DMA Channel %d reset complete\n", channel);
}
