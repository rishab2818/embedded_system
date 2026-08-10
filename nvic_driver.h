#ifndef NVIC_DRIVER_H
#define NVIC_DRIVER_H

#include <stdint.h>
/* Interrupts used or explicitly routed by this application. */
typedef enum {
    WWDG_IRQn = 0,
    ADC_IRQn  = 18,
    TIM2_IRQn = 28
} IRQn_Type;

/**
 * @brief Configures System Priority Grouping.
 */
void NVIC_InitPriorityGrouping(void);

/**
 * @brief Enables a specific peripheral interrupt in the NVIC.
 * @param IRQn Peripheral IRQ Number.
 */
void NVIC_EnableIRQ(IRQn_Type IRQn);

/**
 * @brief Disables a specific peripheral interrupt in the NVIC.
 * @param IRQn Peripheral IRQ Number.
 */
void NVIC_DisableIRQ(IRQn_Type IRQn);

/**
 * @brief Clears a pending peripheral interrupt.
 */
void NVIC_ClearPendingIRQ(IRQn_Type IRQn);

/**
 * @brief Sets preemption priority for a specific vector.
 * @param IRQn Peripheral IRQ Number.
 * @param priority Numerical priority value (0 = Highest, 15 = Lowest).
 */
void NVIC_SetPriority(IRQn_Type IRQn, uint8_t priority);

#endif /* NVIC_DRIVER_H */
