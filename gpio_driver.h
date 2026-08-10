#ifndef GPIO_DRIVER_H
#define GPIO_DRIVER_H

#include "stm32f4xx_map.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    GPIO_MODE_INPUT = 0U,
    GPIO_MODE_OUTPUT = 1U,
    GPIO_MODE_ALTERNATE = 2U,
    GPIO_MODE_ANALOG = 3U
} GPIO_Mode_t;

typedef enum {
    GPIO_OUTPUT_PUSH_PULL = 0U,
    GPIO_OUTPUT_OPEN_DRAIN = 1U
} GPIO_OutputType_t;

typedef enum {
    GPIO_SPEED_LOW = 0U,
    GPIO_SPEED_MEDIUM = 1U,
    GPIO_SPEED_FAST = 2U,
    GPIO_SPEED_HIGH = 3U
} GPIO_Speed_t;

typedef enum {
    GPIO_PULL_NONE = 0U,
    GPIO_PULL_UP = 1U,
    GPIO_PULL_DOWN = 2U
} GPIO_Pull_t;

typedef struct {
    uint8_t pin;
    GPIO_Mode_t mode;
    GPIO_OutputType_t outputType;
    GPIO_Speed_t speed;
    GPIO_Pull_t pull;
    uint8_t alternateFunction;
} GPIO_PinConfig_t;

bool GPIO_ConfigurePin(GPIO_TypeDef *port, const GPIO_PinConfig_t *config);
bool GPIO_ReadPin(const GPIO_TypeDef *port, uint8_t pin);
void GPIO_WritePin(GPIO_TypeDef *port, uint8_t pin, bool high);
void GPIO_TogglePin(GPIO_TypeDef *port, uint8_t pin);

#endif /* GPIO_DRIVER_H */
