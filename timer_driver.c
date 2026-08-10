#include "timer_driver.h"

#include "rcc_clock.h"
#include "stm32f4xx_map.h"

#define TIM2_COUNTER_FREQUENCY_HZ 10000UL
#define TIM2_TICKS_PER_MS \
    (TIM2_COUNTER_FREQUENCY_HZ / 1000UL)
#define TIM2_PRESCALER_VALUE \
    ((APB1_TIMER_FREQ_HZ / TIM2_COUNTER_FREQUENCY_HZ) - 1UL)

#define TIM_CR1_CEN  (1U << 0)
#define TIM_CR1_URS  (1U << 2)
#define TIM_CR2_MMS_UPDATE (2U << 4)
#define TIM_DIER_UIE (1U << 0)
#define TIM_SR_UIF   (1U << 0)
#define TIM_EGR_UG   (1U << 0)

_Static_assert((APB1_TIMER_FREQ_HZ % TIM2_COUNTER_FREQUENCY_HZ) == 0U,
               "TIM2 input clock must divide exactly to the counter clock");
_Static_assert(TIM2_PRESCALER_VALUE <= 0xFFFFU,
               "TIM2 prescaler does not fit the hardware register");

void TIM2_Init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    (void)RCC->APB1ENR;

    RCC->APB1RSTR |= RCC_APB1RSTR_TIM2RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_TIM2RST;

    TIM2->CR1 = TIM_CR1_URS;
    TIM2->CR2 = TIM_CR2_MMS_UPDATE; /* Update event is ADC1 TRGO. */
    TIM2->PSC = TIM2_PRESCALER_VALUE;
    TIM2->ARR = 1U;
    TIM2->CNT = 0U;

    /* Transfer the prescaler into its active shadow register. */
    TIM2->EGR = TIM_EGR_UG;
    TIM2->SR = 0U;
    TIM2->DIER = TIM_DIER_UIE;
}

bool TIM2_SetPeriodMs(uint32_t periodMs)
{
    uint32_t ticks;

    if ((periodMs == 0U) ||
        (periodMs > (UINT32_MAX / TIM2_TICKS_PER_MS))) {
        return false;
    }

    ticks = periodMs * TIM2_TICKS_PER_MS;
    TIM2->ARR = ticks - 1U;
    TIM2->CNT = 0U;
    return true;
}

void TIM2_Start(void)
{
    TIM2->CR1 |= TIM_CR1_CEN;
}

void TIM2_Stop(void)
{
    TIM2->CR1 &= ~TIM_CR1_CEN;
}

bool TIM2_IsUpdateInterruptPending(void)
{
    return ((TIM2->SR & TIM_SR_UIF) != 0U);
}

void TIM2_ClearUpdateInterrupt(void)
{
    TIM2->SR &= ~TIM_SR_UIF;
}
