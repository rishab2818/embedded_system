#include "hardware_crc.h"

#include "stm32f4xx_map.h"

#include <stddef.h>

#define CRC_CR_RESET (1U << 0)
#define CRC32_POLYNOMIAL 0x04C11DB7UL
#define CRC32_INITIAL_VALUE 0xFFFFFFFFUL

#if !defined(__arm__) && !defined(__thumb__)
static uint32_t HostCRC_ProcessWord(uint32_t crc, uint32_t word)
{
    uint32_t bit;

    crc ^= word;
    for (bit = 0U; bit < 32U; ++bit) {
        crc = ((crc & 0x80000000UL) != 0U)
            ? (crc << 1U) ^ CRC32_POLYNOMIAL
            : crc << 1U;
    }
    return crc;
}
#endif

void HardwareCRC_Init(void)
{
#if defined(__arm__) || defined(__thumb__)
    RCC->AHB1ENR |= RCC_AHB1ENR_CRCEN;
    (void)RCC->AHB1ENR;
    CRC->CR = CRC_CR_RESET;
#endif
}

uint32_t HardwareCRC_CalculateWords(const uint32_t *data, size_t wordCount)
{
    size_t index;

    if ((data == NULL) && (wordCount != 0U)) {
        return 0U;
    }

#if defined(__arm__) || defined(__thumb__)
    CRC->CR = CRC_CR_RESET;
    for (index = 0U; index < wordCount; ++index) {
        CRC->DR = data[index];
    }
    return CRC->DR;
#else
    uint32_t crc = CRC32_INITIAL_VALUE;
    for (index = 0U; index < wordCount; ++index) {
        crc = HostCRC_ProcessWord(crc, data[index]);
    }
    return crc;
#endif
}

uint32_t HardwareCRC_CalculateBytes(const uint8_t *data, size_t length)
{
    size_t index = 0U;

    if ((data == NULL) && (length != 0U)) {
        return 0U;
    }

#if defined(__arm__) || defined(__thumb__)
    CRC->CR = CRC_CR_RESET;
#else
    uint32_t crc = CRC32_INITIAL_VALUE;
#endif

    while (index < length) {
        uint32_t word = 0U;
        uint32_t byteIndex;

        /* Pack in arrival order for the peripheral's MSB-first polynomial. */
        for (byteIndex = 0U; byteIndex < 4U; ++byteIndex) {
            word <<= 8U;
            if (index < length) {
                word |= data[index];
                ++index;
            }
        }

#if defined(__arm__) || defined(__thumb__)
        CRC->DR = word;
#else
        crc = HostCRC_ProcessWord(crc, word);
#endif
    }

#if defined(__arm__) || defined(__thumb__)
    return CRC->DR;
#else
    return crc;
#endif
}
