#include "dac_driver.h"

#include "gpio_driver.h"
#include "stm32f4xx_map.h"
#include "system_diagnostics.h"

#define DAC_CR_EN2          (1U << 16)
#define DAC_MAX_12BIT_VALUE 4095U

static uint16_t lowerLimit;
static uint16_t upperLimit = DAC_MAX_12BIT_VALUE;

bool DAC2_InitChannel2(void)
{
    const GPIO_PinConfig_t outputPin = {
        .pin = 5U,
        .mode = GPIO_MODE_ANALOG,
        .outputType = GPIO_OUTPUT_PUSH_PULL,
        .speed = GPIO_SPEED_LOW,
        .pull = GPIO_PULL_NONE,
        .alternateFunction = 0U
    };

    if (!GPIO_ConfigurePin(GPIOA, &outputPin)) {
        return false;
    }

    RCC->APB1ENR |= RCC_APB1ENR_DACEN;
    (void)RCC->APB1ENR;
    RCC->APB1RSTR |= RCC_APB1RSTR_DACRST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_DACRST;

    lowerLimit = 0U;
    upperLimit = DAC_MAX_12BIT_VALUE;
    DAC->DHR12R2 = 0U;
    DAC->CR = DAC_CR_EN2;
    return true;
}

void DAC2_SetLimits(uint16_t minimum, uint16_t maximum)
{
    if (maximum > DAC_MAX_12BIT_VALUE) {
        maximum = DAC_MAX_12BIT_VALUE;
    }
    if (minimum <= maximum) {
        lowerLimit = minimum;
        upperLimit = maximum;
    }
}

void DAC2_Write12Bit(uint16_t value)
{
    if (value < lowerLimit) {
        value = lowerLimit;
    } else if (value > upperLimit) {
        value = upperLimit;
    }
    DAC->DHR12R2 = value;
    SystemDiagnostics_RecordDAC(value);
}
