#ifndef ADC_DRIVER_H
#define ADC_DRIVER_H

#include <stdbool.h>
#include <stdint.h>

bool ADC1_InitChannel0(void);
bool ADC1_StartAcquisition(void);
void ADC1_StartConversion(void);
bool ADC1_IsConversionComplete(void);
uint16_t ADC1_ReadResult(void);
bool ADC1_HasOverrun(void);
void ADC1_ClearOverrun(void);

#endif /* ADC_DRIVER_H */
