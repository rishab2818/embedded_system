#include "flash_driver.h"

#include "stm32f4xx_map.h"

#include <stdint.h>

#define FLASH_KEY1             0x45670123UL
#define FLASH_KEY2             0xCDEF89ABUL
#define FLASH_SR_EOP           (1U << 0)
#define FLASH_SR_ERROR_MASK    ((1U << 1) | (1U << 4) | (1U << 5) | \
                                (1U << 6) | (1U << 7))
#define FLASH_SR_BSY           (1U << 16)
#define FLASH_CR_PG            (1U << 0)
#define FLASH_CR_SER           (1U << 1)
#define FLASH_CR_SNB_MASK      (0xFU << 3)
#define FLASH_CR_PSIZE_WORD    (2U << 8)
#define FLASH_CR_STRT          (1U << 16)
#define FLASH_CR_LOCK          (1UL << 31)
#define FLASH_TIMEOUT_CYCLES   0x02000000UL
#define FLASH_ACR_ICRST        (1U << 11)
#define FLASH_ACR_DCRST        (1U << 12)

static void Flash_ResetCaches(void)
{
    bool instructionCacheEnabled = (FLASH->ACR & FLASH_ACR_ICEN) != 0U;
    bool dataCacheEnabled = (FLASH->ACR & FLASH_ACR_DCEN) != 0U;

    if (instructionCacheEnabled) {
        FLASH->ACR &= ~FLASH_ACR_ICEN;
        FLASH->ACR |= FLASH_ACR_ICRST;
        FLASH->ACR &= ~FLASH_ACR_ICRST;
        FLASH->ACR |= FLASH_ACR_ICEN;
    }
    if (dataCacheEnabled) {
        FLASH->ACR &= ~FLASH_ACR_DCEN;
        FLASH->ACR |= FLASH_ACR_DCRST;
        FLASH->ACR &= ~FLASH_ACR_DCRST;
        FLASH->ACR |= FLASH_ACR_DCEN;
    }
}

static bool Flash_WaitReady(void)
{
    uint32_t timeout = FLASH_TIMEOUT_CYCLES;
    while ((FLASH->SR & FLASH_SR_BSY) != 0U) {
        if (timeout-- == 0U) {
            return false;
        }
    }
    return (FLASH->SR & FLASH_SR_ERROR_MASK) == 0U;
}

static bool Flash_Unlock(void)
{
    if ((FLASH->CR & FLASH_CR_LOCK) != 0U) {
        FLASH->KEYR = FLASH_KEY1;
        FLASH->KEYR = FLASH_KEY2;
    }
    return (FLASH->CR & FLASH_CR_LOCK) == 0U;
}

static void Flash_Lock(void)
{
    FLASH->CR |= FLASH_CR_LOCK;
}

static void Flash_ClearStatus(void)
{
    FLASH->SR = FLASH_SR_EOP | FLASH_SR_ERROR_MASK;
}

bool Flash_EraseSector(uint8_t sectorNumber)
{
    bool success;

    if (sectorNumber > 7U || !Flash_WaitReady() || !Flash_Unlock()) {
        return false;
    }
    Flash_ClearStatus();
    FLASH->CR = (FLASH->CR & ~(FLASH_CR_SNB_MASK | (3U << 8)))
              | FLASH_CR_SER | FLASH_CR_PSIZE_WORD
              | ((uint32_t)sectorNumber << 3U);
    FLASH->CR |= FLASH_CR_STRT;
    success = Flash_WaitReady();
    FLASH->CR &= ~FLASH_CR_SER;
    Flash_ResetCaches();
    Flash_Lock();
    return success;
}

bool Flash_IsRangeErased(uint32_t address, size_t length)
{
    const volatile uint8_t *data = (const volatile uint8_t *)(uintptr_t)address;
    size_t index;

    for (index = 0U; index < length; ++index) {
        if (data[index] != 0xFFU) {
            return false;
        }
    }
    return true;
}

bool Flash_ProgramWords(uint32_t address,
                        const uint32_t *words,
                        size_t wordCount)
{
    size_t index;
    bool success = true;

    if (((address & 3U) != 0U)
        || ((words == NULL) && (wordCount != 0U))
        || !Flash_IsRangeErased(address, wordCount * sizeof(uint32_t))
        || !Flash_WaitReady() || !Flash_Unlock()) {
        return false;
    }

    Flash_ClearStatus();
    FLASH->CR = (FLASH->CR & ~(3U << 8))
              | FLASH_CR_PG | FLASH_CR_PSIZE_WORD;
    for (index = 0U; index < wordCount; ++index) {
        volatile uint32_t *destination =
            (volatile uint32_t *)(uintptr_t)(address + index * 4U);
        *destination = words[index];
        if (!Flash_WaitReady()) {
            success = false;
            break;
        }
    }
    FLASH->CR &= ~FLASH_CR_PG;
    Flash_ResetCaches();
    if (success) {
        for (index = 0U; index < wordCount; ++index) {
            const volatile uint32_t *destination =
                (const volatile uint32_t *)(uintptr_t)(address + index * 4U);
            if (*destination != words[index]) {
                success = false;
                break;
            }
        }
    }
    Flash_Lock();
    return success;
}
