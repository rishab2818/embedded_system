#ifndef WATCHDOG_DRIVER_H
#define WATCHDOG_DRIVER_H

#include <stdbool.h>
#include <stdint.h>

bool IWDG_InitAndStart(uint32_t timeoutMs, uint32_t lsiFrequencyHz);
void IWDG_Refresh(void);

#endif /* WATCHDOG_DRIVER_H */
