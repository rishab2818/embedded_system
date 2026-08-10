#include "gpio_driver.h"

#include <stddef.h>

#define GPIO_PIN_COUNT 16U

static bool GPIO_IsKnownPort(const GPIO_TypeDef *port)
{
    return (port == GPIOA)
        || (port == GPIOB)
        || (port == GPIOC)
        || (port == GPIOD);
}

static bool GPIO_EnablePortClock(GPIO_TypeDef *port)
{
    uint32_t enableBit;

    if (port == GPIOA) {
        enableBit = RCC_AHB1ENR_GPIOAEN;
    } else if (port == GPIOB) {
        enableBit = RCC_AHB1ENR_GPIOBEN;
    } else if (port == GPIOC) {
        enableBit = RCC_AHB1ENR_GPIOCEN;
    } else if (port == GPIOD) {
        enableBit = RCC_AHB1ENR_GPIODEN;
    } else {
        return false;
    }

    RCC->AHB1ENR |= enableBit;
    (void)RCC->AHB1ENR;
    return true;
}

static bool GPIO_IsConfigValid(const GPIO_PinConfig_t *config)
{
    return (config != NULL)
        && (config->pin < GPIO_PIN_COUNT)
        && ((uint32_t)config->mode <= (uint32_t)GPIO_MODE_ANALOG)
        && ((uint32_t)config->outputType <=
            (uint32_t)GPIO_OUTPUT_OPEN_DRAIN)
        && ((uint32_t)config->speed <= (uint32_t)GPIO_SPEED_HIGH)
        && ((uint32_t)config->pull <= (uint32_t)GPIO_PULL_DOWN)
        && (config->alternateFunction <= 15U);
}

bool GPIO_ConfigurePin(GPIO_TypeDef *port, const GPIO_PinConfig_t *config)
{
    uint32_t pin;
    uint32_t twoBitShift;

    if (!GPIO_IsConfigValid(config) || !GPIO_EnablePortClock(port)) {
        return false;
    }

    pin = config->pin;
    twoBitShift = pin * 2U;

    port->OTYPER = (port->OTYPER & ~(1U << pin))
                 | ((uint32_t)config->outputType << pin);
    port->OSPEEDR = (port->OSPEEDR & ~(0x3U << twoBitShift))
                  | ((uint32_t)config->speed << twoBitShift);
    port->PUPDR = (port->PUPDR & ~(0x3U << twoBitShift))
                | ((uint32_t)config->pull << twoBitShift);

    if (config->mode == GPIO_MODE_ALTERNATE) {
        uint32_t afrIndex = pin / 8U;
        uint32_t afrShift = (pin % 8U) * 4U;

        port->AFR[afrIndex] =
            (port->AFR[afrIndex] & ~(0xFU << afrShift))
            | ((uint32_t)config->alternateFunction << afrShift);
    }

    /* Change the mode last, after all mode-specific fields are ready. */
    port->MODER = (port->MODER & ~(0x3U << twoBitShift))
                | ((uint32_t)config->mode << twoBitShift);
    return true;
}

bool GPIO_ReadPin(const GPIO_TypeDef *port, uint8_t pin)
{
    if (!GPIO_IsKnownPort(port) || (pin >= GPIO_PIN_COUNT)) {
        return false;
    }

    return ((port->IDR & (1U << pin)) != 0U);
}

void GPIO_WritePin(GPIO_TypeDef *port, uint8_t pin, bool high)
{
    if (!GPIO_IsKnownPort(port) || (pin >= GPIO_PIN_COUNT)) {
        return;
    }

    port->BSRR = high ? (1U << pin) : (1U << (pin + 16U));
}

void GPIO_TogglePin(GPIO_TypeDef *port, uint8_t pin)
{
    if (!GPIO_IsKnownPort(port) || (pin >= GPIO_PIN_COUNT)) {
        return;
    }

    port->BSRR = ((port->ODR & (1U << pin)) != 0U)
               ? (1U << (pin + 16U))
               : (1U << pin);
}
