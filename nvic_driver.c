#include "nvic_driver.h"
#include "stm32f4xx_map.h"

void NVIC_InitPriorityGrouping(void)
{
    /* Set Priority Grouping to Group 3:
     * 4 bits of preemption priority (16 levels), 0 bits of subpriority.
     * AIRCR requires writing magic key 0x05FA to the upper 16 bits to write successfully. */
    uint32_t reg_val = SCB->AIRCR;
    reg_val &= ~(0xFFFF0000UL | (0x7U << 8)); /* Clear VECTKEY and PRIGROUP bits */
    reg_val |= SCB_AIRCR_VECTKEY_MAGIC | SCB_AIRCR_PRIGROUP_3;
    SCB->AIRCR = reg_val;
}

void NVIC_EnableIRQ(IRQn_Type IRQn)
{
    if ((uint32_t)IRQn < 240U) {
        /* ISER array elements handle 32 interrupts each:
         * Register Index = IRQn / 32
         * Bit Position   = IRQn % 32 */
        NVIC->ISER[((uint32_t)IRQn) >> 5U] = (1U << (((uint32_t)IRQn) & 0x1FU));
    }
}

void NVIC_DisableIRQ(IRQn_Type IRQn)
{
    if ((uint32_t)IRQn < 240U) {
        /* Writing a 1 to ICER bit clears interrupt enable state safely without read-modify-write race conditions */
        NVIC->ICER[((uint32_t)IRQn) >> 5U] = (1U << (((uint32_t)IRQn) & 0x1FU));
    }
}

void NVIC_ClearPendingIRQ(IRQn_Type IRQn)
{
    if ((uint32_t)IRQn < 240U) {
        NVIC->ICPR[((uint32_t)IRQn) >> 5U] =
            (1U << (((uint32_t)IRQn) & 0x1FU));
    }
}

void NVIC_SetPriority(IRQn_Type IRQn, uint8_t priority)
{
    if ((uint32_t)IRQn < 240U) {
        /* STM32 uses top 4 bits of priority byte. Shift priority value left by 4. */
        NVIC->IPR[(uint32_t)IRQn] = (uint8_t)((priority & 0x0FU) << 4U);
    }
}
