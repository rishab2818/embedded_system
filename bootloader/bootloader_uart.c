#include "bootloader_uart.h"

#include "gpio_driver.h"
#include "rcc_clock.h"
#include "stm32f4xx_map.h"

#define USART_SR_RXNE (1U << 5)
#define USART_SR_TC   (1U << 6)
#define USART_SR_TXE  (1U << 7)
#define USART_CR1_RE  (1U << 2)
#define USART_CR1_TE  (1U << 3)
#define USART_CR1_UE  (1U << 13)

bool BootUART_Init(uint32_t baudRate)
{
    const GPIO_PinConfig_t tx = {
        2U, GPIO_MODE_ALTERNATE, GPIO_OUTPUT_PUSH_PULL,
        GPIO_SPEED_HIGH, GPIO_PULL_UP, 7U
    };
    const GPIO_PinConfig_t rx = {
        3U, GPIO_MODE_ALTERNATE, GPIO_OUTPUT_PUSH_PULL,
        GPIO_SPEED_HIGH, GPIO_PULL_UP, 7U
    };
    uint32_t divisor;

    if ((baudRate == 0U) || !GPIO_ConfigurePin(GPIOA, &tx)
        || !GPIO_ConfigurePin(GPIOA, &rx)) {
        return false;
    }
    divisor = (APB1_FREQ_HZ + baudRate / 2U) / baudRate;
    if ((divisor == 0U) || (divisor > 0xFFFFU)) {
        return false;
    }
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    (void)RCC->APB1ENR;
    RCC->APB1RSTR |= RCC_APB1RSTR_USART2RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_USART2RST;
    USART2->CR1 = 0U;
    USART2->CR2 = 0U;
    USART2->CR3 = 0U;
    USART2->BRR = divisor;
    USART2->CR1 = USART_CR1_RE | USART_CR1_TE | USART_CR1_UE;
    return true;
}

bool BootUART_ReadByte(uint8_t *byte, uint32_t timeoutCycles)
{
    if (byte == NULL) {
        return false;
    }
    while ((USART2->SR & USART_SR_RXNE) == 0U) {
        if (timeoutCycles-- == 0U) {
            return false;
        }
    }
    *byte = (uint8_t)USART2->DR;
    return true;
}

bool BootUART_Write(const uint8_t *data, size_t length,
                    uint32_t timeoutCycles)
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
    while ((length != 0U) && ((USART2->SR & USART_SR_TC) == 0U)) {
        if (timeoutCycles-- == 0U) {
            return false;
        }
    }
    return true;
}
