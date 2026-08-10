#include "boot_metadata.h"

#include "flash_driver.h"
#include "hardware_crc.h"
#include "memory_layout.h"

#include <stddef.h>
#include <stdint.h>

#define BOOT_RECORD_MAGIC  0x424F4F54UL
#define BOOT_RECORD_COMMIT 0xC33CA55AUL
#define BOOT_CONFIRM_TICKS 3U

typedef struct {
    uint32_t magic;
    BootMetadata_t metadata;
    uint32_t crc;
    uint32_t commit;
} BootRecord_t;

static BootMetadata_t applicationMetadata;
static bool applicationMetadataLoaded;
static bool applicationConfirmed;

_Static_assert((sizeof(BootRecord_t) % 4U) == 0U,
               "Boot metadata record must be word aligned");

static uint32_t BootRecord_CRC(const BootRecord_t *record)
{
    return HardwareCRC_CalculateBytes(
        (const uint8_t *)&record->metadata,
        sizeof(record->metadata));
}

void BootMetadata_SetDefaults(BootMetadata_t *metadata)
{
    if (metadata != NULL) {
        *metadata = (BootMetadata_t){0};
        metadata->state = BOOT_STATE_STABLE;
    }
}

bool BootMetadata_Load(BootMetadata_t *metadata)
{
    uint32_t offset;
    bool found = false;
    BootRecord_t latest = {0};

    if (metadata == NULL) {
        return false;
    }
    for (offset = 0U;
         offset + sizeof(BootRecord_t) <= BOOT_METADATA_SIZE_BYTES;
         offset += sizeof(BootRecord_t)) {
        const BootRecord_t *record = (const BootRecord_t *)(uintptr_t)
            (BOOT_METADATA_ADDRESS + offset);
        if (record->magic == 0xFFFFFFFFUL) {
            break;
        }
        if ((record->magic == BOOT_RECORD_MAGIC)
            && (record->commit == BOOT_RECORD_COMMIT)
            && (record->crc == BootRecord_CRC(record))
            && (!found
                || (record->metadata.sequence > latest.metadata.sequence))) {
            latest = *record;
            found = true;
        }
    }
    if (found) {
        *metadata = latest.metadata;
    } else {
        BootMetadata_SetDefaults(metadata);
    }
    return found;
}

static uint32_t BootMetadata_FindFreeAddress(void)
{
    uint32_t offset;
    for (offset = 0U;
         offset + sizeof(BootRecord_t) <= BOOT_METADATA_SIZE_BYTES;
         offset += sizeof(BootRecord_t)) {
        if (Flash_IsRangeErased(BOOT_METADATA_ADDRESS + offset,
                                sizeof(BootRecord_t))) {
            return BOOT_METADATA_ADDRESS + offset;
        }
    }
    return 0U;
}

bool BootMetadata_Save(const BootMetadata_t *metadata)
{
    BootRecord_t record;
    BootMetadata_t current;
    uint32_t address;
    const size_t preCommitWords =
        (sizeof(record) - sizeof(record.commit)) / sizeof(uint32_t);

    if (metadata == NULL) {
        return false;
    }
    (void)BootMetadata_Load(&current);
    record.magic = BOOT_RECORD_MAGIC;
    record.metadata = *metadata;
    record.metadata.sequence = current.sequence + 1U;
    record.crc = BootRecord_CRC(&record);
    record.commit = BOOT_RECORD_COMMIT;

    address = BootMetadata_FindFreeAddress();
    if (address == 0U) {
        if (!Flash_EraseSector(BOOT_METADATA_SECTOR)) {
            return false;
        }
        address = BOOT_METADATA_ADDRESS;
    }
    return Flash_ProgramWords(address, (const uint32_t *)&record,
                              preCommitWords)
        && Flash_ProgramWords(address + (uint32_t)(preCommitWords * 4U),
                              &record.commit, 1U);
}

bool BootMetadata_ConfirmApplication(void)
{
    BootMetadata_t metadata;

    if (!BootMetadata_Load(&metadata)) {
        return true;
    }
    if (metadata.state != BOOT_STATE_TRIAL) {
        return true;
    }
    metadata.state = BOOT_STATE_STABLE;
    metadata.trialAttemptsRemaining = 0U;
    if (metadata.activeVersion > metadata.minimumVersion) {
        metadata.minimumVersion = metadata.activeVersion;
    }
    return BootMetadata_Save(&metadata);
}

void BootMetadata_ApplicationInit(void)
{
    applicationMetadataLoaded = BootMetadata_Load(&applicationMetadata);
    applicationConfirmed = !applicationMetadataLoaded
        || (applicationMetadata.state != BOOT_STATE_TRIAL);
}

void BootMetadata_ServiceHealthyApplication(uint32_t timerExecutionCount)
{
    if (!applicationConfirmed && (timerExecutionCount >= BOOT_CONFIRM_TICKS)) {
        applicationConfirmed = BootMetadata_ConfirmApplication();
    }
}
