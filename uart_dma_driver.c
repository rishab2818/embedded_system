#include "uart_dma_driver.h"

#include "app_config.h"
#include "gpio_driver.h"
#include "rcc_clock.h"
#include "stm32f4xx_map.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>

#define USART_SR_PE       (1U << 0)
#define USART_SR_FE       (1U << 1)
#define USART_SR_NE       (1U << 2)
#define USART_SR_ORE      (1U << 3)
#define USART_SR_TC       (1U << 6)
#define USART_SR_TXE      (1U << 7)
#define USART_SR_ERROR_MASK \
    (USART_SR_PE | USART_SR_FE | USART_SR_NE | USART_SR_ORE)
#define USART_CR1_RE      (1U << 2)
#define USART_CR1_TE      (1U << 3)
#define USART_CR1_UE      (1U << 13)
#define USART_CR3_DMAR    (1U << 6)

#define DMA_SXCR_EN       (1U << 0)
#define DMA_SXCR_CIRC     (1U << 8)
#define DMA_SXCR_MINC     (1U << 10)
#define DMA_SXCR_PL_HIGH  (2U << 16)
#define DMA_SXCR_DBM      (1U << 18)
#define DMA_SXCR_CT       (1U << 19)
#define DMA_SXCR_CHSEL_4  (4U << 25)

#define DMA_STREAM5_FEIF  (1U << 6)
#define DMA_STREAM5_DMEIF (1U << 8)
#define DMA_STREAM5_TEIF  (1U << 9)
#define DMA_STREAM5_HTIF  (1U << 10)
#define DMA_STREAM5_TCIF  (1U << 11)
#define DMA_STREAM5_ALL_FLAGS \
    (DMA_STREAM5_FEIF | DMA_STREAM5_DMEIF | DMA_STREAM5_TEIF | \
     DMA_STREAM5_HTIF | DMA_STREAM5_TCIF)
#define DMA_STREAM5_ERROR_FLAGS \
    (DMA_STREAM5_FEIF | DMA_STREAM5_DMEIF | DMA_STREAM5_TEIF)

#define DMA_DISABLE_TIMEOUT 1000000UL

static volatile uint8_t uartRxBuffer0[APP_UART_RX_BUFFER_SIZE]
    __attribute__((aligned(4)));
static volatile uint8_t uartRxBuffer1[APP_UART_RX_BUFFER_SIZE]
    __attribute__((aligned(4)));
static uint32_t activeTarget;
static size_t consumedOffset[2U];
static bool recoveryEvent;
static UART_DMA_Stats_t stats;

static uint32_t SaturatingAdd(uint32_t value, uint32_t increment)
{
    return (UINT32_MAX - value < increment)
        ? UINT32_MAX : value + increment;
}

static bool USART2_ConfigurePins(void)
{
    const GPIO_PinConfig_t transmitPin = {
        .pin = 2U,
        .mode = GPIO_MODE_ALTERNATE,
        .outputType = GPIO_OUTPUT_PUSH_PULL,
        .speed = GPIO_SPEED_HIGH,
        .pull = GPIO_PULL_UP,
        .alternateFunction = 7U
    };
    const GPIO_PinConfig_t receivePin = {
        .pin = 3U,
        .mode = GPIO_MODE_ALTERNATE,
        .outputType = GPIO_OUTPUT_PUSH_PULL,
        .speed = GPIO_SPEED_HIGH,
        .pull = GPIO_PULL_UP,
        .alternateFunction = 7U
    };

    return GPIO_ConfigurePin(GPIOA, &transmitPin)
        && GPIO_ConfigurePin(GPIOA, &receivePin);
}

static bool DMA1_Stream5_Disable(void)
{
    uint32_t timeout = DMA_DISABLE_TIMEOUT;

    DMA1_Stream5->CR &= ~DMA_SXCR_EN;
    while ((DMA1_Stream5->CR & DMA_SXCR_EN) != 0U) {
        if (timeout-- == 0U) {
            return false;
        }
    }
    return true;
}

static void USART2_ClearErrors(void)
{
    volatile uint32_t discard;

    discard = USART2->SR;
    discard = USART2->DR;
    (void)discard;
}

static bool USART2_Configure(uint32_t baudRate)
{
    uint32_t baudDivisor;

    if ((baudRate == 0U) || !USART2_ConfigurePins()) {
        return false;
    }

    baudDivisor = (APB1_FREQ_HZ + (baudRate / 2U)) / baudRate;
    if ((baudDivisor == 0U) || (baudDivisor > 0xFFFFU)) {
        return false;
    }

    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    (void)RCC->APB1ENR;
    RCC->APB1RSTR |= RCC_APB1RSTR_USART2RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_USART2RST;

    USART2->CR1 = 0U;
    USART2->CR2 = 0U;
    USART2->CR3 = USART_CR3_DMAR;
    USART2->BRR = baudDivisor;
    USART2->CR1 = USART_CR1_RE | USART_CR1_TE;
    return true;
}

static bool DMA1_Stream5_Configure(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;
    (void)RCC->AHB1ENR;

    if (!DMA1_Stream5_Disable()) {
        return false;
    }

    DMA1->HIFCR = DMA_STREAM5_ALL_FLAGS;
    DMA1_Stream5->PAR = (uint32_t)(uintptr_t)&USART2->DR;
    DMA1_Stream5->M0AR = (uint32_t)(uintptr_t)uartRxBuffer0;
    DMA1_Stream5->M1AR = (uint32_t)(uintptr_t)uartRxBuffer1;
    DMA1_Stream5->NDTR = APP_UART_RX_BUFFER_SIZE;
    DMA1_Stream5->FCR = 0U;
    DMA1_Stream5->CR = DMA_SXCR_CHSEL_4 | DMA_SXCR_PL_HIGH
                     | DMA_SXCR_MINC | DMA_SXCR_CIRC | DMA_SXCR_DBM;

    activeTarget = 0U;
    consumedOffset[0] = 0U;
    consumedOffset[1] = 0U;
    recoveryEvent = false;
    stats = (UART_DMA_Stats_t){0};
    return true;
}

static bool DMA1_Stream5_Snapshot(uint32_t *target, size_t *writeOffset)
{
    uint32_t attempt;

    for (attempt = 0U; attempt < 3U; ++attempt) {
        uint32_t targetBefore =
            ((DMA1_Stream5->CR & DMA_SXCR_CT) != 0U) ? 1U : 0U;
        uint32_t remaining = DMA1_Stream5->NDTR;
        uint32_t targetAfter =
            ((DMA1_Stream5->CR & DMA_SXCR_CT) != 0U) ? 1U : 0U;

        if ((targetBefore == targetAfter)
            && (remaining <= APP_UART_RX_BUFFER_SIZE)) {
            *target = targetBefore;
            *writeOffset = APP_UART_RX_BUFFER_SIZE - remaining;
            return true;
        }
    }
    return false;
}

bool UART_DMA_RX_Init(uint32_t baudRate)
{
    return USART2_Configure(baudRate) && DMA1_Stream5_Configure();
}

bool UART_DMA_RX_Start(void)
{
    DMA1->HIFCR = DMA_STREAM5_ALL_FLAGS;
    DMA1_Stream5->CR |= DMA_SXCR_EN;
    if ((DMA1_Stream5->CR & DMA_SXCR_EN) == 0U) {
        return false;
    }
    USART2->CR1 |= USART_CR1_UE;
    return ((USART2->CR1 & USART_CR1_UE) != 0U);
}

bool UART_DMA_RX_Recover(void)
{
    bool wasEnabled = (USART2->CR1 & USART_CR1_UE) != 0U;

    USART2->CR3 &= ~USART_CR3_DMAR;
    if (!DMA1_Stream5_Disable()) {
        return false;
    }

    USART2_ClearErrors();
    DMA1->HIFCR = DMA_STREAM5_ALL_FLAGS;
    DMA1_Stream5->M0AR = (uint32_t)(uintptr_t)uartRxBuffer0;
    DMA1_Stream5->M1AR = (uint32_t)(uintptr_t)uartRxBuffer1;
    DMA1_Stream5->NDTR = APP_UART_RX_BUFFER_SIZE;
    DMA1_Stream5->CR &= ~DMA_SXCR_CT;
    activeTarget = 0U;
    consumedOffset[0] = 0U;
    consumedOffset[1] = 0U;
    DMA1_Stream5->CR |= DMA_SXCR_EN;
    USART2->CR3 |= USART_CR3_DMAR;
    if (wasEnabled) {
        USART2->CR1 |= USART_CR1_UE;
    }
    stats.recoveryCount = SaturatingAdd(stats.recoveryCount, 1U);
    recoveryEvent = true;
    return (DMA1_Stream5->CR & DMA_SXCR_EN) != 0U;
}

static bool UART_DMA_CheckAndRecoverErrors(void)
{
    uint32_t dmaErrors = DMA1->HISR & DMA_STREAM5_ERROR_FLAGS;
    uint32_t uartErrors = USART2->SR & USART_SR_ERROR_MASK;

    if ((dmaErrors == 0U) && (uartErrors == 0U)) {
        return true;
    }
    if (dmaErrors != 0U) {
        stats.dmaErrorCount = SaturatingAdd(stats.dmaErrorCount, 1U);
    }
    if (uartErrors != 0U) {
        stats.uartErrorCount = SaturatingAdd(stats.uartErrorCount, 1U);
    }
    stats.droppedBufferCount = SaturatingAdd(stats.droppedBufferCount, 1U);
    (void)UART_DMA_RX_Recover();
    return false;
}

size_t UART_DMA_RX_ReadAvailable(
    UART_DMA_BufferView_t views[UART_DMA_MAX_VIEWS_PER_READ])
{
    uint32_t currentTarget;
    size_t writeOffset;
    size_t viewCount = 0U;
    uint32_t status;

    if ((views == NULL) || !UART_DMA_CheckAndRecoverErrors()) {
        return 0U;
    }
    if (!DMA1_Stream5_Snapshot(&currentTarget, &writeOffset)) {
        stats.overrunCount = SaturatingAdd(stats.overrunCount, 1U);
        stats.droppedBufferCount = SaturatingAdd(stats.droppedBufferCount, 1U);
        (void)UART_DMA_RX_Recover();
        return 0U;
    }

    status = DMA1->HISR;
    if ((currentTarget == activeTarget)
        && ((status & DMA_STREAM5_TCIF) != 0U)) {
        /* CT returned to the same target: at least two buffers were lost. */
        stats.overrunCount = SaturatingAdd(stats.overrunCount, 1U);
        stats.droppedBufferCount = SaturatingAdd(stats.droppedBufferCount, 2U);
        (void)UART_DMA_RX_Recover();
        return 0U;
    }

    if (currentTarget == activeTarget) {
        if (writeOffset < consumedOffset[currentTarget]) {
            stats.overrunCount = SaturatingAdd(stats.overrunCount, 1U);
            stats.droppedBufferCount =
                SaturatingAdd(stats.droppedBufferCount, 1U);
            (void)UART_DMA_RX_Recover();
            return 0U;
        }
        if (writeOffset > consumedOffset[currentTarget]) {
            const volatile uint8_t *buffer =
                (currentTarget == 0U) ? uartRxBuffer0 : uartRxBuffer1;
            views[0].data = &buffer[consumedOffset[currentTarget]];
            views[0].length = writeOffset - consumedOffset[currentTarget];
            consumedOffset[currentTarget] = writeOffset;
            viewCount = 1U;
        }
    } else {
        const volatile uint8_t *oldBuffer =
            (activeTarget == 0U) ? uartRxBuffer0 : uartRxBuffer1;
        const volatile uint8_t *newBuffer =
            (currentTarget == 0U) ? uartRxBuffer0 : uartRxBuffer1;

        if (consumedOffset[activeTarget] < APP_UART_RX_BUFFER_SIZE) {
            views[viewCount].data = &oldBuffer[consumedOffset[activeTarget]];
            views[viewCount].length =
                APP_UART_RX_BUFFER_SIZE - consumedOffset[activeTarget];
            ++viewCount;
        }
        consumedOffset[activeTarget] = 0U;
        activeTarget = currentTarget;
        if (writeOffset > 0U) {
            views[viewCount].data = newBuffer;
            views[viewCount].length = writeOffset;
            ++viewCount;
        }
        consumedOffset[currentTarget] = writeOffset;
    }

    if (viewCount > 0U) {
        uint32_t count = 0U;
        size_t index;
        for (index = 0U; index < viewCount; ++index) {
            count = SaturatingAdd(count, (uint32_t)views[index].length);
        }
        stats.bytesConsumed = SaturatingAdd(stats.bytesConsumed, count);
    }
    DMA1->HIFCR = DMA_STREAM5_HTIF | DMA_STREAM5_TCIF;
    return viewCount;
}

bool UART_DMA_RX_IsHealthy(void)
{
    return ((DMA1->HISR & DMA_STREAM5_ERROR_FLAGS) == 0U)
        && ((USART2->SR & USART_SR_ERROR_MASK) == 0U);
}

bool UART_DMA_RX_TakeRecoveryEvent(void)
{
    bool result = recoveryEvent;
    recoveryEvent = false;
    return result;
}

const UART_DMA_Stats_t *UART_DMA_RX_GetStats(void)
{
    return &stats;
}

bool UART2_Write(const uint8_t *data, size_t length, uint32_t timeoutCycles)
{
    size_t index;

    if ((data == NULL) && (length != 0U)) {
        return false;
    }
    for (index = 0U; index < length; ++index) {
        uint32_t timeout = timeoutCycles;
        while ((USART2->SR & USART_SR_TXE) == 0U) {
            if (timeout-- == 0U) {
                return false;
            }
        }
        USART2->DR = data[index];
    }
    if (length > 0U) {
        uint32_t timeout = timeoutCycles;
        while ((USART2->SR & USART_SR_TC) == 0U) {
            if (timeout-- == 0U) {
                return false;
            }
        }
    }
    return true;
}
