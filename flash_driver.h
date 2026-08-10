#ifndef FLASH_DRIVER_H
#define FLASH_DRIVER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool Flash_EraseSector(uint8_t sectorNumber);
bool Flash_ProgramWords(uint32_t address,
                        const uint32_t *words,
                        size_t wordCount);
bool Flash_IsRangeErased(uint32_t address, size_t length);

#endif /* FLASH_DRIVER_H */
