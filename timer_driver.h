#ifndef TIMER_DRIVER_H
#define TIMER_DRIVER_H

#include <stdbool.h>
#include <stdint.h>

void TIM2_Init(void);
bool TIM2_SetPeriodMs(uint32_t periodMs);
void TIM2_Start(void);
void TIM2_Stop(void);
bool TIM2_IsUpdateInterruptPending(void);
void TIM2_ClearUpdateInterrupt(void);

#endif /* TIMER_DRIVER_H */
