#include "fault_log.h"

#include "stm32f4xx_map.h"
#include "system_diagnostics.h"

#include <stddef.h>

#define SCB_ICSR_VECTACTIVE_MASK 0x1FFU
#define CFSR_STACKING_ERROR_MASK ((1U << 4) | (1U << 12))

static uint32_t FaultLog_Classify(uint32_t exceptionNumber)
{
    switch (exceptionNumber) {
    case 2U:
        return FAULT_CODE_NMI;
    case 3U:
        return FAULT_CODE_HARDFAULT;
    case 4U:
        return FAULT_CODE_MEMMANAGE;
    case 5U:
        return FAULT_CODE_BUSFAULT;
    case 6U:
        return FAULT_CODE_USAGEFAULT;
    default:
        return FAULT_CODE_UNEXPECTED_IRQ;
    }
}

static volatile FaultLog_Record_t faultRecord
    __attribute__((section(".noinit.fault_log"), aligned(4)));

static void FaultLog_MemoryBarrier(void)
{
#if defined(__arm__) || defined(__thumb__)
    __asm volatile ("dmb" ::: "memory");
#else
    __asm volatile ("" ::: "memory");
#endif
}

bool FaultLog_IsValid(void)
{
    return (faultRecord.magic == FAULT_LOG_MAGIC)
        && (faultRecord.version == FAULT_LOG_VERSION);
}

void FaultLog_Capture(const uint32_t *exceptionStack,
                      uint32_t exceptionReturn,
                      uint32_t rawStackPointer)
{
    uint32_t previousCount = FaultLog_IsValid()
        ? faultRecord.captureCount
        : 0U;
    uint32_t cfsr = SCB->CFSR;

    faultRecord.magic = 0U;
    faultRecord.version = FAULT_LOG_VERSION;
    faultRecord.captureCount =
        (previousCount == UINT32_MAX) ? UINT32_MAX : previousCount + 1U;
    faultRecord.exceptionNumber = SCB->ICSR & SCB_ICSR_VECTACTIVE_MASK;
    faultRecord.faultCode = FaultLog_Classify(faultRecord.exceptionNumber);
    faultRecord.resetReason = RCC->CSR;
    faultRecord.exceptionReturn = exceptionReturn;
    faultRecord.stackPointer = rawStackPointer;
    faultRecord.icsr = SCB->ICSR;
    faultRecord.cfsr = cfsr;
    faultRecord.hfsr = SCB->HFSR;
    faultRecord.dfsr = SCB->DFSR;
    faultRecord.mmfar = SCB->MMFAR;
    faultRecord.bfar = SCB->BFAR;
    faultRecord.afsr = SCB->AFSR;

    if ((exceptionStack != NULL)
        && ((cfsr & CFSR_STACKING_ERROR_MASK) == 0U)) {
        faultRecord.stackedR0 = exceptionStack[0];
        faultRecord.stackedR1 = exceptionStack[1];
        faultRecord.stackedR2 = exceptionStack[2];
        faultRecord.stackedR3 = exceptionStack[3];
        faultRecord.stackedR12 = exceptionStack[4];
        faultRecord.stackedLr = exceptionStack[5];
        faultRecord.stackedPc = exceptionStack[6];
        faultRecord.stackedXpsr = exceptionStack[7];
    } else {
        faultRecord.stackedR0 = 0U;
        faultRecord.stackedR1 = 0U;
        faultRecord.stackedR2 = 0U;
        faultRecord.stackedR3 = 0U;
        faultRecord.stackedR12 = 0U;
        faultRecord.stackedLr = 0U;
        faultRecord.stackedPc = 0U;
        faultRecord.stackedXpsr = 0U;
    }

    FaultLog_MemoryBarrier();
    faultRecord.magic = FAULT_LOG_MAGIC;
    FaultLog_MemoryBarrier();
}

void FaultLog_RecordRecoveryRequest(uint32_t faultCode)
{
    uint32_t previousCount = FaultLog_IsValid()
        ? faultRecord.captureCount
        : 0U;

    faultRecord.magic = 0U;
    faultRecord.version = FAULT_LOG_VERSION;
    faultRecord.captureCount =
        (previousCount == UINT32_MAX) ? UINT32_MAX : previousCount + 1U;
    faultRecord.faultCode = faultCode;
    faultRecord.resetReason = RCC->CSR;
    faultRecord.exceptionNumber = 0U;
    faultRecord.exceptionReturn = 0U;
    faultRecord.stackPointer = 0U;
    faultRecord.icsr = SCB->ICSR;
    faultRecord.cfsr = SCB->CFSR;
    faultRecord.hfsr = SCB->HFSR;
    faultRecord.dfsr = SCB->DFSR;
    faultRecord.mmfar = SCB->MMFAR;
    faultRecord.bfar = SCB->BFAR;
    faultRecord.afsr = SCB->AFSR;
    faultRecord.stackedR0 = 0U;
    faultRecord.stackedR1 = 0U;
    faultRecord.stackedR2 = 0U;
    faultRecord.stackedR3 = 0U;
    faultRecord.stackedR12 = 0U;
    faultRecord.stackedLr = 0U;
    faultRecord.stackedPc = 0U;
    faultRecord.stackedXpsr = 0U;
    FaultLog_MemoryBarrier();
    faultRecord.magic = FAULT_LOG_MAGIC;
    FaultLog_MemoryBarrier();
}

const volatile FaultLog_Record_t *FaultLog_GetRecord(void)
{
    return &faultRecord;
}

void FaultLog_Clear(void)
{
    faultRecord.magic = 0U;
    FaultLog_MemoryBarrier();
}
