#ifndef PERSISTENT_CONFIG_H
#define PERSISTENT_CONFIG_H

#include <stdbool.h>
#include <stdint.h>

#define PERSISTENT_CONFIG_VERSION 1U

typedef struct {
    uint32_t uartBaudRate;
    uint32_t watchdogTimeoutMs;
    uint16_t dacMinimum;
    uint16_t dacMaximum;
    int16_t adcOffset;
    uint16_t adcGainQ15;
    uint8_t gpioOutputDefaults;
    uint8_t reserved[3U];
} PersistentConfig_t;

void PersistentConfig_SetDefaults(PersistentConfig_t *config);
bool PersistentConfig_IsValid(const PersistentConfig_t *config);
bool PersistentConfig_Load(PersistentConfig_t *config);
bool PersistentConfig_Save(const PersistentConfig_t *config);
uint32_t PersistentConfig_GetSequence(void);

#endif /* PERSISTENT_CONFIG_H */
