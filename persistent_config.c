#include "persistent_config.h"

#include "app_config.h"
#include "flash_driver.h"
#include "hardware_crc.h"
#include "memory_layout.h"

#include <stddef.h>
#include <stdint.h>

#define CONFIG_FLASH_ADDRESS CONFIG_STORAGE_ADDRESS
#define CONFIG_FLASH_SIZE    CONFIG_STORAGE_SIZE_BYTES
#define CONFIG_FLASH_SECTOR  CONFIG_STORAGE_SECTOR
#define CONFIG_RECORD_MAGIC  0x43464731UL
#define CONFIG_RECORD_COMMIT 0xA55A3CC3UL

typedef struct {
    uint32_t magic;
    uint32_t sequence;
    PersistentConfig_t config;
    uint32_t crc;
    uint32_t commit;
} ConfigRecord_t;

static uint32_t activeSequence;

_Static_assert((sizeof(ConfigRecord_t) % 4U) == 0U,
               "Flash configuration record must be word aligned");

static uint32_t ConfigRecord_CRC(const ConfigRecord_t *record)
{
    return HardwareCRC_CalculateBytes(
        (const uint8_t *)&record->sequence,
        sizeof(record->sequence) + sizeof(record->config));
}

void PersistentConfig_SetDefaults(PersistentConfig_t *config)
{
    if (config != NULL) {
        config->uartBaudRate = APP_UART_BAUD_RATE;
        config->watchdogTimeoutMs = APP_WATCHDOG_TIMEOUT_MS;
        config->dacMinimum = 0U;
        config->dacMaximum = 4095U;
        config->adcOffset = 0;
        config->adcGainQ15 = 32768U;
        config->gpioOutputDefaults = 0U;
        config->reserved[0] = 0U;
        config->reserved[1] = 0U;
        config->reserved[2] = 0U;
    }
}

bool PersistentConfig_IsValid(const PersistentConfig_t *config)
{
    return (config != NULL)
        && (config->uartBaudRate >= 1200UL)
        && (config->uartBaudRate <= 3000000UL)
        && (config->watchdogTimeoutMs >= 1100UL)
        && (config->watchdogTimeoutMs <= 2500UL)
        && (config->dacMinimum <= config->dacMaximum)
        && (config->dacMaximum <= 4095U)
        && (config->adcGainQ15 >= 16384U)
        && (config->adcGainQ15 <= 49152U)
        && ((config->gpioOutputDefaults & 0xFCU) == 0U);
}

bool PersistentConfig_Load(PersistentConfig_t *config)
{
    uint32_t offset;
    bool found = false;
    ConfigRecord_t latest = {0};

    if (config == NULL) {
        return false;
    }
    for (offset = 0U;
         offset + sizeof(ConfigRecord_t) <= CONFIG_FLASH_SIZE;
         offset += sizeof(ConfigRecord_t)) {
        const ConfigRecord_t *record = (const ConfigRecord_t *)(uintptr_t)
            (CONFIG_FLASH_ADDRESS + offset);

        if (record->magic == 0xFFFFFFFFUL) {
            break;
        }
        if ((record->magic == CONFIG_RECORD_MAGIC)
            && (record->commit == CONFIG_RECORD_COMMIT)
            && PersistentConfig_IsValid(&record->config)
            && (record->crc == ConfigRecord_CRC(record))
            && (!found || (record->sequence > latest.sequence))) {
            latest = *record;
            found = true;
        }
    }

    if (found) {
        *config = latest.config;
        activeSequence = latest.sequence;
    } else {
        PersistentConfig_SetDefaults(config);
        activeSequence = 0U;
    }
    return found;
}

static uint32_t PersistentConfig_FindFreeAddress(void)
{
    uint32_t offset;
    for (offset = 0U;
         offset + sizeof(ConfigRecord_t) <= CONFIG_FLASH_SIZE;
         offset += sizeof(ConfigRecord_t)) {
        if (Flash_IsRangeErased(CONFIG_FLASH_ADDRESS + offset,
                                sizeof(ConfigRecord_t))) {
            return CONFIG_FLASH_ADDRESS + offset;
        }
    }
    return 0U;
}

bool PersistentConfig_Save(const PersistentConfig_t *config)
{
    ConfigRecord_t record;
    uint32_t address;
    const size_t preCommitWords =
        (sizeof(ConfigRecord_t) - sizeof(record.commit)) / sizeof(uint32_t);

    if (!PersistentConfig_IsValid(config)) {
        return false;
    }
    record.magic = CONFIG_RECORD_MAGIC;
    record.sequence = activeSequence + 1U;
    record.config = *config;
    record.crc = ConfigRecord_CRC(&record);
    record.commit = CONFIG_RECORD_COMMIT;

    address = PersistentConfig_FindFreeAddress();
    if (address == 0U) {
        if (!Flash_EraseSector(CONFIG_FLASH_SECTOR)) {
            return false;
        }
        address = CONFIG_FLASH_ADDRESS;
    }

    if (!Flash_ProgramWords(address, (const uint32_t *)&record,
                            preCommitWords)
        || !Flash_ProgramWords(address + (uint32_t)(preCommitWords * 4U),
                               &record.commit, 1U)) {
        return false;
    }
    activeSequence = record.sequence;
    return true;
}

uint32_t PersistentConfig_GetSequence(void)
{
    return activeSequence;
}
