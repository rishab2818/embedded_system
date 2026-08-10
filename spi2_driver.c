#include "spi2_driver.h"

#include "gpio_driver.h"
#include "rcc_clock.h"
#include "stm32f4xx_map.h"

#include <stddef.h>
#include <stdint.h>

#define SPI_CR1_CPHA       (1U << 0)
#define SPI_CR1_CPOL       (1U << 1)
#define SPI_CR1_MSTR       (1U << 2)
#define SPI_CR1_BR_SHIFT   3U
#define SPI_CR1_SPE        (1U << 6)
#define SPI_CR1_SSI        (1U << 8)
#define SPI_CR1_SSM        (1U << 9)
#define SPI_CR2_RXDMAEN    (1U << 0)
#define SPI_CR2_TXDMAEN    (1U << 1)
#define SPI_SR_RXNE        (1U << 0)
#define SPI_SR_TXE         (1U << 1)
#define SPI_SR_OVR         (1U << 6)
#define SPI_SR_BSY         (1U << 7)

#define DMA_SXCR_EN        (1U << 0)
#define DMA_SXCR_DIR_M2P   (1U << 6)
#define DMA_SXCR_MINC      (1U << 10)
#define DMA_SXCR_PL_HIGH   (2U << 16)
#define DMA_STREAM3_FLAGS  (0x3DUL << 22)
#define DMA_STREAM3_TCIF   (1UL << 27)
#define DMA_STREAM3_ERRORS ((1UL << 22) | (1UL << 24) | (1UL << 25))
#define DMA_STREAM4_FLAGS  0x3DUL
#define DMA_STREAM4_TCIF   (1U << 5)
#define DMA_STREAM4_ERRORS ((1U << 0) | (1U << 2) | (1U << 3))

static bool SPI2_ConfigurePins(void)
{
    const GPIO_PinConfig_t pins[3U] = {
        {13U, GPIO_MODE_ALTERNATE, GPIO_OUTPUT_PUSH_PULL,
         GPIO_SPEED_HIGH, GPIO_PULL_NONE, 5U},
        {14U, GPIO_MODE_ALTERNATE, GPIO_OUTPUT_PUSH_PULL,
         GPIO_SPEED_HIGH, GPIO_PULL_NONE, 5U},
        {15U, GPIO_MODE_ALTERNATE, GPIO_OUTPUT_PUSH_PULL,
         GPIO_SPEED_HIGH, GPIO_PULL_NONE, 5U}
    };

    return GPIO_ConfigurePin(GPIOB, &pins[0])
        && GPIO_ConfigurePin(GPIOB, &pins[1])
        && GPIO_ConfigurePin(GPIOB, &pins[2]);
}

static bool DMA_Disable(DMA_Stream_TypeDef *stream, uint32_t timeout)
{
    stream->CR &= ~DMA_SXCR_EN;
    while ((stream->CR & DMA_SXCR_EN) != 0U) {
        if (timeout-- == 0U) {
            return false;
        }
    }
    return true;
}

bool SPI2_Init(uint32_t bitRateHz)
{
    uint32_t divisor = 2U;
    uint32_t br = 0U;

    if ((bitRateHz == 0U) || !SPI2_ConfigurePins()) {
        return false;
    }
    while ((APB1_FREQ_HZ / divisor > bitRateHz) && (br < 7U)) {
        divisor <<= 1U;
        ++br;
    }

    RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;
    (void)RCC->APB1ENR;
    RCC->APB1RSTR |= RCC_APB1RSTR_SPI2RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_SPI2RST;

    SPI2->CR1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI
              | (br << SPI_CR1_BR_SHIFT);
    SPI2->CR2 = 0U;
    SPI2->CR1 |= SPI_CR1_SPE;
    return true;
}

bool SPI2_Transfer(const uint8_t *transmit,
                   uint8_t *receive,
                   size_t length,
                   uint32_t timeoutCycles)
{
    size_t index;

    if ((length != 0U) && ((transmit == NULL) || (receive == NULL))) {
        return false;
    }
    for (index = 0U; index < length; ++index) {
        uint32_t timeout = timeoutCycles;
        while ((SPI2->SR & SPI_SR_TXE) == 0U) {
            if (timeout-- == 0U) {
                return false;
            }
        }
        *((volatile uint8_t *)&SPI2->DR) = transmit[index];
        timeout = timeoutCycles;
        while ((SPI2->SR & SPI_SR_RXNE) == 0U) {
            if (timeout-- == 0U) {
                return false;
            }
        }
        receive[index] = *((volatile uint8_t *)&SPI2->DR);
    }
    return true;
}

bool SPI2_TransferDMA(const uint8_t *transmit,
                      uint8_t *receive,
                      size_t length,
                      uint32_t timeoutCycles)
{
    volatile uint32_t discard;
    uint32_t timeout = timeoutCycles;

    if ((transmit == NULL) || (receive == NULL)
        || (length == 0U) || (length > 65535U)
        || !DMA_Disable(DMA1_Stream3, timeoutCycles)
        || !DMA_Disable(DMA1_Stream4, timeoutCycles)) {
        return false;
    }

    DMA1->LIFCR = DMA_STREAM3_FLAGS;
    DMA1->HIFCR = DMA_STREAM4_FLAGS;
    DMA1_Stream3->PAR = (uint32_t)(uintptr_t)&SPI2->DR;
    DMA1_Stream3->M0AR = (uint32_t)(uintptr_t)receive;
    DMA1_Stream3->NDTR = length;
    DMA1_Stream3->FCR = 0U;
    DMA1_Stream3->CR = DMA_SXCR_MINC | DMA_SXCR_PL_HIGH;
    DMA1_Stream4->PAR = (uint32_t)(uintptr_t)&SPI2->DR;
    DMA1_Stream4->M0AR = (uint32_t)(uintptr_t)transmit;
    DMA1_Stream4->NDTR = length;
    DMA1_Stream4->FCR = 0U;
    DMA1_Stream4->CR = DMA_SXCR_DIR_M2P | DMA_SXCR_MINC | DMA_SXCR_PL_HIGH;

    SPI2->CR2 |= SPI_CR2_RXDMAEN | SPI_CR2_TXDMAEN;
    DMA1_Stream3->CR |= DMA_SXCR_EN;
    DMA1_Stream4->CR |= DMA_SXCR_EN;
    while (((DMA1->LISR & DMA_STREAM3_TCIF) == 0U)
           || ((DMA1->HISR & DMA_STREAM4_TCIF) == 0U)) {
        if (((DMA1->LISR & DMA_STREAM3_ERRORS) != 0U)
            || ((DMA1->HISR & DMA_STREAM4_ERRORS) != 0U)
            || (timeout-- == 0U)) {
            SPI2->CR2 &= ~(SPI_CR2_RXDMAEN | SPI_CR2_TXDMAEN);
            (void)DMA_Disable(DMA1_Stream3, timeoutCycles);
            (void)DMA_Disable(DMA1_Stream4, timeoutCycles);
            return false;
        }
    }
    while ((SPI2->SR & SPI_SR_BSY) != 0U) {
        if (timeout-- == 0U) {
            SPI2->CR2 &= ~(SPI_CR2_RXDMAEN | SPI_CR2_TXDMAEN);
            (void)DMA_Disable(DMA1_Stream3, timeoutCycles);
            (void)DMA_Disable(DMA1_Stream4, timeoutCycles);
            return false;
        }
    }
    SPI2->CR2 &= ~(SPI_CR2_RXDMAEN | SPI_CR2_TXDMAEN);
    (void)DMA_Disable(DMA1_Stream3, timeoutCycles);
    (void)DMA_Disable(DMA1_Stream4, timeoutCycles);
    if ((SPI2->SR & SPI_SR_OVR) != 0U) {
        discard = SPI2->DR;
        discard = SPI2->SR;
        (void)discard;
    }
    return true;
}
