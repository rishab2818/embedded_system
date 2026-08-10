#ifndef HARDWARE_CRC_H
#define HARDWARE_CRC_H

#include <stddef.h>
#include <stdint.h>

/*
 * STM32F407 CRC-32: polynomial 0x04C11DB7, initial value 0xFFFFFFFF,
 * no reflection and no final XOR. A final partial word is zero padded.
 */
void HardwareCRC_Init(void);
uint32_t HardwareCRC_CalculateBytes(const uint8_t *data, size_t length);
uint32_t HardwareCRC_CalculateWords(const uint32_t *data, size_t wordCount);

#endif /* HARDWARE_CRC_H */
