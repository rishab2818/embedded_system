#ifndef SPI2_DRIVER_H
#define SPI2_DRIVER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool SPI2_Init(uint32_t bitRateHz);
bool SPI2_Transfer(const uint8_t *transmit,
                   uint8_t *receive,
                   size_t length,
                   uint32_t timeoutCycles);
bool SPI2_TransferDMA(const uint8_t *transmit,
                      uint8_t *receive,
                      size_t length,
                      uint32_t timeoutCycles);

#endif /* SPI2_DRIVER_H */
