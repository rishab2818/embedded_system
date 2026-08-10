#ifndef FAULT_LOG_H
#define FAULT_LOG_H

#include <stdbool.h>
#include <stdint.h>

#define FAULT_LOG_MAGIC   0x464C4F47UL
#define FAULT_LOG_VERSION 2UL

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t captureCount;
    uint32_t faultCode;
    uint32_t resetReason;
    uint32_t exceptionNumber;
    uint32_t exceptionReturn;
    uint32_t stackPointer;
    uint32_t icsr;
    uint32_t cfsr;
    uint32_t hfsr;
    uint32_t dfsr;
    uint32_t mmfar;
    uint32_t bfar;
    uint32_t afsr;
    uint32_t stackedR0;
    uint32_t stackedR1;
    uint32_t stackedR2;
    uint32_t stackedR3;
    uint32_t stackedR12;
    uint32_t stackedLr;
    uint32_t stackedPc;
    uint32_t stackedXpsr;
} FaultLog_Record_t;

void FaultLog_Capture(const uint32_t *exceptionStack,
                      uint32_t exceptionReturn,
                      uint32_t rawStackPointer);
void FaultLog_RecordRecoveryRequest(uint32_t faultCode);
bool FaultLog_IsValid(void);
const volatile FaultLog_Record_t *FaultLog_GetRecord(void);
void FaultLog_Clear(void);

#endif /* FAULT_LOG_H */
