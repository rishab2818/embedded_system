#ifndef BOOT_METADATA_H
#define BOOT_METADATA_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    BOOT_STATE_STABLE = 0U,
    BOOT_STATE_TRIAL = 1U,
    BOOT_STATE_RECOVERY_REQUESTED = 2U
} BootState_t;

typedef struct {
    uint32_t sequence;
    uint32_t state;
    uint32_t activeVersion;
    uint32_t activeSize;
    uint32_t activeCRC;
    uint32_t rollbackVersion;
    uint32_t rollbackSize;
    uint32_t rollbackCRC;
    uint32_t trialAttemptsRemaining;
    uint32_t minimumVersion;
} BootMetadata_t;

void BootMetadata_SetDefaults(BootMetadata_t *metadata);
bool BootMetadata_Load(BootMetadata_t *metadata);
bool BootMetadata_Save(const BootMetadata_t *metadata);
bool BootMetadata_ConfirmApplication(void);
void BootMetadata_ApplicationInit(void);
void BootMetadata_ServiceHealthyApplication(uint32_t timerExecutionCount);

#endif /* BOOT_METADATA_H */
