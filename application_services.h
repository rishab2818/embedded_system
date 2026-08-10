#ifndef APPLICATION_SERVICES_H
#define APPLICATION_SERVICES_H

#include <stdint.h>

#include "persistent_config.h"

void ApplicationServices_Init(PersistentConfig_t *config);
void Timer_Service(void);
void ADC_Service(uint16_t conversionResult);

#endif /* APPLICATION_SERVICES_H */
