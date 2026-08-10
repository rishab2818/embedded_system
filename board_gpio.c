#include "board_gpio.h"

#include "gpio_driver.h"

bool BoardGPIO_Init(uint8_t outputDefaults)
{
    const GPIO_PinConfig_t inputConfig = {
        .pin = 13U,
        .mode = GPIO_MODE_INPUT,
        .outputType = GPIO_OUTPUT_PUSH_PULL,
        .speed = GPIO_SPEED_LOW,
        .pull = GPIO_PULL_DOWN,
        .alternateFunction = 0U
    };
    const GPIO_PinConfig_t output1Config = {
        .pin = 12U,
        .mode = GPIO_MODE_OUTPUT,
        .outputType = GPIO_OUTPUT_PUSH_PULL,
        .speed = GPIO_SPEED_LOW,
        .pull = GPIO_PULL_NONE,
        .alternateFunction = 0U
    };
    const GPIO_PinConfig_t output2Config = {
        .pin = 13U,
        .mode = GPIO_MODE_OUTPUT,
        .outputType = GPIO_OUTPUT_PUSH_PULL,
        .speed = GPIO_SPEED_LOW,
        .pull = GPIO_PULL_NONE,
        .alternateFunction = 0U
    };

    if (!(GPIO_ConfigurePin(GPIOC, &inputConfig)
          && GPIO_ConfigurePin(GPIOD, &output1Config)
          && GPIO_ConfigurePin(GPIOD, &output2Config))) {
        return false;
    }

    GPIO_WritePin(GPIOD, 12U, (outputDefaults & 0x01U) != 0U);
    GPIO_WritePin(GPIOD, 13U, (outputDefaults & 0x02U) != 0U);
    return true;
}

bool BoardGPIO_WriteOutput(uint8_t outputIndex, bool high)
{
    if (outputIndex > 1U) {
        return false;
    }
    GPIO_WritePin(GPIOD, (uint8_t)(12U + outputIndex), high);
    return true;
}

bool BoardGPIO_ReadRecoverySwitch(void)
{
    return GPIO_ReadPin(GPIOC, 13U);
}
