#include "i2c1_driver.h"

#include "gpio_driver.h"
#include "rcc_clock.h"
#include "stm32f4xx_map.h"

#include <stddef.h>
#include <stdint.h>

#define I2C_CR1_PE          (1U << 0)
#define I2C_CR1_START       (1U << 8)
#define I2C_CR1_STOP        (1U << 9)
#define I2C_CR1_ACK         (1U << 10)
#define I2C_CR1_POS         (1U << 11)
#define I2C_CR1_SWRST       (1U << 15)
#define I2C_CR2_DMAEN       (1U << 11)
#define I2C_CR2_LAST        (1U << 12)
#define I2C_SR1_SB          (1U << 0)
#define I2C_SR1_ADDR        (1U << 1)
#define I2C_SR1_BTF         (1U << 2)
#define I2C_SR1_RXNE        (1U << 6)
#define I2C_SR1_TXE         (1U << 7)
#define I2C_SR1_ERROR_MASK  ((1U << 8) | (1U << 9) | (1U << 10) | \
                             (1U << 11) | (1U << 12) | (1U << 14))
#define I2C_SR2_BUSY        (1U << 1)

#define DMA_SXCR_EN         (1U << 0)
#define DMA_SXCR_DIR_M2P    (1U << 6)
#define DMA_SXCR_MINC       (1U << 10)
#define DMA_SXCR_PL_HIGH    (2U << 16)
#define DMA_SXCR_CHSEL_1    (1U << 25)
#define DMA_STREAM0_FLAGS   0x3DU
#define DMA_STREAM0_TCIF    (1U << 5)
#define DMA_STREAM0_ERRORS  ((1U << 0) | (1U << 2) | (1U << 3))
#define DMA_STREAM7_FLAGS   (0x3DUL << 22)
#define DMA_STREAM7_TCIF    (1UL << 27)
#define DMA_STREAM7_ERRORS  ((1UL << 22) | (1UL << 24) | (1UL << 25))

static bool I2C1_ConfigurePins(void)
{
    const GPIO_PinConfig_t scl = {
        6U, GPIO_MODE_ALTERNATE, GPIO_OUTPUT_OPEN_DRAIN,
        GPIO_SPEED_HIGH, GPIO_PULL_UP, 4U
    };
    const GPIO_PinConfig_t sda = {
        7U, GPIO_MODE_ALTERNATE, GPIO_OUTPUT_OPEN_DRAIN,
        GPIO_SPEED_HIGH, GPIO_PULL_UP, 4U
    };
    return GPIO_ConfigurePin(GPIOB, &scl)
        && GPIO_ConfigurePin(GPIOB, &sda);
}

static bool WaitSR1(uint32_t mask, uint32_t timeout)
{
    while ((I2C1->SR1 & mask) == 0U) {
        uint32_t errors = I2C1->SR1 & I2C_SR1_ERROR_MASK;
        if (errors != 0U) {
            I2C1->SR1 &= ~errors;
            return false;
        }
        if (timeout-- == 0U) {
            return false;
        }
    }
    return true;
}

static bool I2C1_StartAddress(uint8_t address7Bit, bool read,
                              uint32_t timeout)
{
    if (address7Bit > 0x7FU) {
        return false;
    }
    while ((I2C1->SR2 & I2C_SR2_BUSY) != 0U) {
        if (timeout-- == 0U) {
            return false;
        }
    }
    I2C1->CR1 |= I2C_CR1_START;
    if (!WaitSR1(I2C_SR1_SB, timeout)) {
        I2C1->CR1 |= I2C_CR1_STOP;
        return false;
    }
    I2C1->DR = ((uint32_t)address7Bit << 1U) | (read ? 1U : 0U);
    if (!WaitSR1(I2C_SR1_ADDR, timeout)) {
        I2C1->CR1 |= I2C_CR1_STOP;
        return false;
    }
    return true;
}

static void I2C1_ClearAddress(void)
{
    volatile uint32_t discard = I2C1->SR1;
    discard = I2C1->SR2;
    (void)discard;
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

bool I2C1_Init(uint32_t busFrequencyHz)
{
    uint32_t peripheralMHz = APB1_FREQ_HZ / 1000000UL;
    uint32_t ccr;

    if ((busFrequencyHz < 10000UL) || (busFrequencyHz > 100000UL)
        || !I2C1_ConfigurePins()) {
        return false;
    }
    ccr = APB1_FREQ_HZ / (2UL * busFrequencyHz);
    if ((ccr < 4U) || (ccr > 0xFFFU)) {
        return false;
    }

    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;
    (void)RCC->APB1ENR;
    RCC->APB1RSTR |= RCC_APB1RSTR_I2C1RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_I2C1RST;

    I2C1->CR1 = 0U;
    I2C1->CR2 = peripheralMHz;
    I2C1->CCR = ccr;
    I2C1->TRISE = peripheralMHz + 1U;
    I2C1->CR1 = I2C_CR1_PE | I2C_CR1_ACK;
    return true;
}

bool I2C1_MasterTransmit(uint8_t address7Bit, const uint8_t *data,
                         size_t length, uint32_t timeoutCycles)
{
    size_t index;

    if (((data == NULL) && (length != 0U))
        || !I2C1_StartAddress(address7Bit, false, timeoutCycles)) {
        return false;
    }
    I2C1_ClearAddress();
    for (index = 0U; index < length; ++index) {
        if (!WaitSR1(I2C_SR1_TXE, timeoutCycles)) {
            I2C1->CR1 |= I2C_CR1_STOP;
            return false;
        }
        I2C1->DR = data[index];
    }
    if ((length != 0U) && !WaitSR1(I2C_SR1_BTF, timeoutCycles)) {
        I2C1->CR1 |= I2C_CR1_STOP;
        return false;
    }
    I2C1->CR1 |= I2C_CR1_STOP;
    return true;
}

bool I2C1_MasterReceive(uint8_t address7Bit, uint8_t *data,
                        size_t length, uint32_t timeoutCycles)
{
    size_t remaining = length;

    if ((data == NULL) || (length == 0U)) {
        return false;
    }
    I2C1->CR1 = (I2C1->CR1 | I2C_CR1_ACK) & ~I2C_CR1_POS;
    if (!I2C1_StartAddress(address7Bit, true, timeoutCycles)) {
        return false;
    }

    if (length == 1U) {
        I2C1->CR1 &= ~I2C_CR1_ACK;
        I2C1_ClearAddress();
        I2C1->CR1 |= I2C_CR1_STOP;
        if (!WaitSR1(I2C_SR1_RXNE, timeoutCycles)) {
            return false;
        }
        data[0] = (uint8_t)I2C1->DR;
    } else if (length == 2U) {
        I2C1->CR1 |= I2C_CR1_POS;
        I2C1->CR1 &= ~I2C_CR1_ACK;
        I2C1_ClearAddress();
        if (!WaitSR1(I2C_SR1_BTF, timeoutCycles)) {
            I2C1->CR1 |= I2C_CR1_STOP;
            return false;
        }
        I2C1->CR1 |= I2C_CR1_STOP;
        data[0] = (uint8_t)I2C1->DR;
        data[1] = (uint8_t)I2C1->DR;
    } else {
        size_t index = 0U;
        I2C1_ClearAddress();
        while (remaining > 3U) {
            if (!WaitSR1(I2C_SR1_RXNE, timeoutCycles)) {
                I2C1->CR1 |= I2C_CR1_STOP;
                return false;
            }
            data[index++] = (uint8_t)I2C1->DR;
            --remaining;
        }
        if (!WaitSR1(I2C_SR1_BTF, timeoutCycles)) {
            return false;
        }
        I2C1->CR1 &= ~I2C_CR1_ACK;
        data[index++] = (uint8_t)I2C1->DR;
        --remaining;
        if (!WaitSR1(I2C_SR1_BTF, timeoutCycles)) {
            return false;
        }
        I2C1->CR1 |= I2C_CR1_STOP;
        data[index++] = (uint8_t)I2C1->DR;
        data[index] = (uint8_t)I2C1->DR;
    }
    I2C1->CR1 = (I2C1->CR1 | I2C_CR1_ACK) & ~I2C_CR1_POS;
    return true;
}

bool I2C1_MasterTransmitDMA(uint8_t address7Bit, const uint8_t *data,
                            size_t length, uint32_t timeoutCycles)
{
    uint32_t timeout = timeoutCycles;

    if ((data == NULL) || (length == 0U) || (length > 65535U)
        || !DMA_Disable(DMA1_Stream7, timeoutCycles)
        || !I2C1_StartAddress(address7Bit, false, timeoutCycles)) {
        return false;
    }
    DMA1->HIFCR = DMA_STREAM7_FLAGS;
    DMA1_Stream7->PAR = (uint32_t)(uintptr_t)&I2C1->DR;
    DMA1_Stream7->M0AR = (uint32_t)(uintptr_t)data;
    DMA1_Stream7->NDTR = length;
    DMA1_Stream7->FCR = 0U;
    DMA1_Stream7->CR = DMA_SXCR_CHSEL_1 | DMA_SXCR_DIR_M2P
                     | DMA_SXCR_MINC | DMA_SXCR_PL_HIGH;
    I2C1->CR2 |= I2C_CR2_DMAEN;
    DMA1_Stream7->CR |= DMA_SXCR_EN;
    I2C1_ClearAddress();
    while ((DMA1->HISR & DMA_STREAM7_TCIF) == 0U) {
        if (((DMA1->HISR & DMA_STREAM7_ERRORS) != 0U)
            || (timeout-- == 0U)) {
            I2C1->CR1 |= I2C_CR1_STOP;
            I2C1->CR2 &= ~I2C_CR2_DMAEN;
            (void)DMA_Disable(DMA1_Stream7, timeoutCycles);
            return false;
        }
    }
    if (!WaitSR1(I2C_SR1_BTF, timeoutCycles)) {
        I2C1->CR1 |= I2C_CR1_STOP;
        I2C1->CR2 &= ~I2C_CR2_DMAEN;
        (void)DMA_Disable(DMA1_Stream7, timeoutCycles);
        return false;
    }
    I2C1->CR1 |= I2C_CR1_STOP;
    I2C1->CR2 &= ~I2C_CR2_DMAEN;
    return DMA_Disable(DMA1_Stream7, timeoutCycles);
}

bool I2C1_MasterReceiveDMA(uint8_t address7Bit, uint8_t *data,
                           size_t length, uint32_t timeoutCycles)
{
    uint32_t timeout = timeoutCycles;

    if (length < 3U) {
        return I2C1_MasterReceive(address7Bit, data, length, timeoutCycles);
    }
    if ((data == NULL) || (length > 65535U)
        || !DMA_Disable(DMA1_Stream0, timeoutCycles)) {
        return false;
    }
    I2C1->CR1 |= I2C_CR1_ACK;
    I2C1->CR2 |= I2C_CR2_LAST;
    if (!I2C1_StartAddress(address7Bit, true, timeoutCycles)) {
        I2C1->CR2 &= ~I2C_CR2_LAST;
        return false;
    }
    DMA1->LIFCR = DMA_STREAM0_FLAGS;
    DMA1_Stream0->PAR = (uint32_t)(uintptr_t)&I2C1->DR;
    DMA1_Stream0->M0AR = (uint32_t)(uintptr_t)data;
    DMA1_Stream0->NDTR = length;
    DMA1_Stream0->FCR = 0U;
    DMA1_Stream0->CR = DMA_SXCR_CHSEL_1 | DMA_SXCR_MINC | DMA_SXCR_PL_HIGH;
    I2C1->CR2 |= I2C_CR2_DMAEN;
    DMA1_Stream0->CR |= DMA_SXCR_EN;
    I2C1_ClearAddress();
    while ((DMA1->LISR & DMA_STREAM0_TCIF) == 0U) {
        if (((DMA1->LISR & DMA_STREAM0_ERRORS) != 0U)
            || (timeout-- == 0U)) {
            I2C1->CR1 |= I2C_CR1_STOP;
            I2C1->CR2 &= ~(I2C_CR2_DMAEN | I2C_CR2_LAST);
            (void)DMA_Disable(DMA1_Stream0, timeoutCycles);
            return false;
        }
    }
    I2C1->CR1 |= I2C_CR1_STOP;
    I2C1->CR2 &= ~(I2C_CR2_DMAEN | I2C_CR2_LAST);
    I2C1->CR1 |= I2C_CR1_ACK;
    return DMA_Disable(DMA1_Stream0, timeoutCycles);
}
