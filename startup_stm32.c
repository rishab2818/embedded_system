#include <stdint.h>

#include "fault_log.h"
#include "stm32f4xx_map.h"
#include "system_control.h"

extern uint32_t _estack;

extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;

extern int main(void);

void Reset_Handler(void);

__attribute__((noreturn))
void Default_Handler_C(uint32_t *exceptionStack, uint32_t exceptionReturn,
                       uint32_t rawStackPointer)
{
    FaultLog_Capture(exceptionStack, exceptionReturn, rawStackPointer);
    SystemControl_Reset();
}

#if defined(__arm__) || defined(__thumb__)
__attribute__((naked, noreturn))
void Default_Handler(void)
{
    __asm volatile (
        "tst lr, #4\n"
        "ite eq\n"
        "mrseq r0, msp\n"
        "mrsne r0, psp\n"
        "mov r2, r0\n"
        /* Extended FP frames place the basic R0-xPSR frame 72 bytes later. */
        "tst lr, #0x10\n"
        "it eq\n"
        "addeq r0, r0, #72\n"
        "mov r1, lr\n"
        "b Default_Handler_C\n");
}
#else
__attribute__((noreturn))
void Default_Handler(void)
{
    Default_Handler_C((uint32_t *)0, 0U, 0U);
}
#endif

#define WEAK_DEFAULT __attribute__((weak, alias("Default_Handler")))

void NMI_Handler(void) WEAK_DEFAULT;
void HardFault_Handler(void) WEAK_DEFAULT;
void MemManage_Handler(void) WEAK_DEFAULT;
void BusFault_Handler(void) WEAK_DEFAULT;
void UsageFault_Handler(void) WEAK_DEFAULT;
void SVC_Handler(void) WEAK_DEFAULT;
void DebugMon_Handler(void) WEAK_DEFAULT;
void PendSV_Handler(void) WEAK_DEFAULT;
void SysTick_Handler(void) WEAK_DEFAULT;

void TIM2_IRQHandler(void);
void ADC_IRQHandler(void);

__attribute__((section(".isr_vector"), used))
void (* const vector_table[16U + 82U])(void) = {
    [0]  = (void (*)(void))&_estack,
    [1]  = Reset_Handler,
    [2]  = NMI_Handler,
    [3]  = HardFault_Handler,
    [4]  = MemManage_Handler,
    [5]  = BusFault_Handler,
    [6]  = UsageFault_Handler,
    [11] = SVC_Handler,
    [12] = DebugMon_Handler,
    [14] = PendSV_Handler,
    [15] = SysTick_Handler,

    /* Every unused external IRQ is deliberately routed to Default_Handler. */
    [16U + 0U]  = Default_Handler,  /* WWDG: IWDG has no interrupt vector. */
    [16U + 1U]  = Default_Handler,
    [16U + 2U]  = Default_Handler,
    [16U + 3U]  = Default_Handler,
    [16U + 4U]  = Default_Handler,
    [16U + 5U]  = Default_Handler,
    [16U + 6U]  = Default_Handler,
    [16U + 7U]  = Default_Handler,
    [16U + 8U]  = Default_Handler,
    [16U + 9U]  = Default_Handler,
    [16U + 10U] = Default_Handler,
    [16U + 11U] = Default_Handler,
    [16U + 12U] = Default_Handler,
    [16U + 13U] = Default_Handler,
    [16U + 14U] = Default_Handler,
    [16U + 15U] = Default_Handler,
    [16U + 16U] = Default_Handler,
    [16U + 17U] = Default_Handler,
    [16U + 18U] = ADC_IRQHandler,
    [16U + 19U] = Default_Handler,
    [16U + 20U] = Default_Handler,
    [16U + 21U] = Default_Handler,
    [16U + 22U] = Default_Handler,
    [16U + 23U] = Default_Handler,
    [16U + 24U] = Default_Handler,
    [16U + 25U] = Default_Handler,
    [16U + 26U] = Default_Handler,
    [16U + 27U] = Default_Handler,
    [16U + 28U] = TIM2_IRQHandler,
    [16U + 29U] = Default_Handler,
    [16U + 30U] = Default_Handler,
    [16U + 31U] = Default_Handler,
    [16U + 32U] = Default_Handler,
    [16U + 33U] = Default_Handler,
    [16U + 34U] = Default_Handler,
    [16U + 35U] = Default_Handler,
    [16U + 36U] = Default_Handler,
    [16U + 37U] = Default_Handler,
    [16U + 38U] = Default_Handler,
    [16U + 39U] = Default_Handler,
    [16U + 40U] = Default_Handler,
    [16U + 41U] = Default_Handler,
    [16U + 42U] = Default_Handler,
    [16U + 43U] = Default_Handler,
    [16U + 44U] = Default_Handler,
    [16U + 45U] = Default_Handler,
    [16U + 46U] = Default_Handler,
    [16U + 47U] = Default_Handler,
    [16U + 48U] = Default_Handler,
    [16U + 49U] = Default_Handler,
    [16U + 50U] = Default_Handler,
    [16U + 51U] = Default_Handler,
    [16U + 52U] = Default_Handler,
    [16U + 53U] = Default_Handler,
    [16U + 54U] = Default_Handler,
    [16U + 55U] = Default_Handler,
    [16U + 56U] = Default_Handler,
    [16U + 57U] = Default_Handler,
    [16U + 58U] = Default_Handler,
    [16U + 59U] = Default_Handler,
    [16U + 60U] = Default_Handler,
    [16U + 61U] = Default_Handler,
    [16U + 62U] = Default_Handler,
    [16U + 63U] = Default_Handler,
    [16U + 64U] = Default_Handler,
    [16U + 65U] = Default_Handler,
    [16U + 66U] = Default_Handler,
    [16U + 67U] = Default_Handler,
    [16U + 68U] = Default_Handler,
    [16U + 69U] = Default_Handler,
    [16U + 70U] = Default_Handler,
    [16U + 71U] = Default_Handler,
    [16U + 72U] = Default_Handler,
    [16U + 73U] = Default_Handler,
    [16U + 74U] = Default_Handler,
    [16U + 75U] = Default_Handler,
    [16U + 76U] = Default_Handler,
    [16U + 77U] = Default_Handler,
    [16U + 78U] = Default_Handler,
    [16U + 79U] = Default_Handler,
    [16U + 80U] = Default_Handler,
    [16U + 81U] = Default_Handler,
};

void Reset_Handler(void)
{
    uint32_t *source = &_sidata;
    uint32_t *destination = &_sdata;

    /* Required when the application is linked into boot slot A. */
    SCB->VTOR = (uint32_t)(uintptr_t)vector_table;

    while (destination < &_edata) {
        *destination++ = *source++;
    }

    destination = &_sbss;
    while (destination < &_ebss) {
        *destination++ = 0U;
    }

    (void)main();
    while (1) {
        /* main() must not return on bare metal. */
    }
}
