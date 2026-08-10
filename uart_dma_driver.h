#ifndef UART_DMA_DRIVER_H
#define UART_DMA_DRIVER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    const volatile uint8_t *data;
    size_t length;
} UART_DMA_BufferView_t;

typedef struct {
    uint32_t bytesConsumed;
    uint32_t uartErrorCount;
    uint32_t dmaErrorCount;
    uint32_t overrunCount;
    uint32_t droppedBufferCount;
    uint32_t recoveryCount;
} UART_DMA_Stats_t;

#define UART_DMA_MAX_VIEWS_PER_READ 2U

/* Configures USART2 RX and DMA1 Stream 5 without enabling interrupts. */
bool UART_DMA_RX_Init(uint32_t baudRate);
bool UART_DMA_RX_Start(void);

/*
 * Returns up to two zero-copy views containing every byte received since the
 * previous call. When DMA changed target, view 0 is the completed old-buffer
 * tail and view 1 is the new-buffer head. Consume views immediately.
 */
size_t UART_DMA_RX_ReadAvailable(
    UART_DMA_BufferView_t views[UART_DMA_MAX_VIEWS_PER_READ]);
bool UART_DMA_RX_IsHealthy(void);
bool UART_DMA_RX_Recover(void);
bool UART_DMA_RX_TakeRecoveryEvent(void);
const UART_DMA_Stats_t *UART_DMA_RX_GetStats(void);

/* Polling transmit; no USART or DMA transmit interrupt is enabled. */
bool UART2_Write(const uint8_t *data, size_t length, uint32_t timeoutCycles);

#endif /* UART_DMA_DRIVER_H */
