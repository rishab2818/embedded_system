#ifndef I2C1_DRIVER_H
#define I2C1_DRIVER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool I2C1_Init(uint32_t busFrequencyHz);
bool I2C1_MasterTransmit(uint8_t address7Bit, const uint8_t *data,
                         size_t length, uint32_t timeoutCycles);
bool I2C1_MasterReceive(uint8_t address7Bit, uint8_t *data,
                        size_t length, uint32_t timeoutCycles);
bool I2C1_MasterTransmitDMA(uint8_t address7Bit, const uint8_t *data,
                            size_t length, uint32_t timeoutCycles);
bool I2C1_MasterReceiveDMA(uint8_t address7Bit, uint8_t *data,
                           size_t length, uint32_t timeoutCycles);

#endif /* I2C1_DRIVER_H */
