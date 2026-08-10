#include "system_control.h"

#include "stm32f4xx_map.h"

#define SCB_AIRCR_SYSRESETREQ (1U << 2)
#define SCB_AIRCR_PRIGROUP_MASK (7U << 8)
#define SCB_SHCSR_MEMFAULTENA   (1U << 16)
#define SCB_SHCSR_BUSFAULTENA   (1U << 17)
#define SCB_SHCSR_USGFAULTENA   (1U << 18)
#define SCB_CCR_UNALIGN_TRP     (1U << 3)
#define SCB_CCR_DIV_0_TRP       (1U << 4)

void SystemControl_EnableFaultHandlers(void)
{
    SCB->SHCSR |= SCB_SHCSR_MEMFAULTENA
                | SCB_SHCSR_BUSFAULTENA
                | SCB_SHCSR_USGFAULTENA;
    SCB->CCR |= SCB_CCR_UNALIGN_TRP | SCB_CCR_DIV_0_TRP;
}

void SystemControl_Reset(void)
{
#if defined(__arm__) || defined(__thumb__)
    __asm volatile ("dsb" ::: "memory");
#endif
    SCB->AIRCR = SCB_AIRCR_VECTKEY_MAGIC
               | (SCB->AIRCR & SCB_AIRCR_PRIGROUP_MASK)
               | SCB_AIRCR_SYSRESETREQ;
#if defined(__arm__) || defined(__thumb__)
    __asm volatile ("dsb" ::: "memory");
#endif
    while (1) {
        /* Reset request is handled by the Cortex-M system controller. */
    }
}
