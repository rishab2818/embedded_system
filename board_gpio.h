#ifndef BOARD_GPIO_H
#define BOARD_GPIO_H

#include <stdbool.h>
#include <stdint.h>

bool BoardGPIO_Init(uint8_t outputDefaults);
bool BoardGPIO_WriteOutput(uint8_t outputIndex, bool high);
bool BoardGPIO_ReadRecoverySwitch(void);

#endif /* BOARD_GPIO_H */
