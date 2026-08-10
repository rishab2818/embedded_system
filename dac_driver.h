#ifndef DAC_DRIVER_H
#define DAC_DRIVER_H

#include <stdbool.h>
#include <stdint.h>

bool DAC2_InitChannel2(void);
void DAC2_SetLimits(uint16_t minimum, uint16_t maximum);
void DAC2_Write12Bit(uint16_t value);

#endif /* DAC_DRIVER_H */
