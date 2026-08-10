#include "system_diagnostics.h"

#include "fault_log.h"
#include "stm32f4xx_map.h"

#include <limits.h>

static volatile SystemDiagnostics_t diagnostics;

static uint32_t SaturatingIncrement(uint32_t value)
{
    return (value == UINT32_MAX) ? UINT32_MAX : value + 1U;
}

void SystemDiagnostics_Init(void)
{
    uint32_t resetFlags = RCC->CSR;
    const volatile FaultLog_Record_t *record = FaultLog_GetRecord();

    diagnostics.resetFlags = resetFlags;
    diagnostics.timerExecutionCount = 0U;
    diagnostics.adcConversionCount = 0U;
    diagnostics.uartErrorCount = 0U;
    diagnostics.dmaErrorCount = 0U;
    diagnostics.uartOverrunCount = 0U;
    diagnostics.droppedBufferCount = 0U;
    diagnostics.uartRecoveryCount = 0U;
    diagnostics.validPacketCount = 0U;
    diagnostics.crcErrorCount = 0U;
    diagnostics.formatErrorCount = 0U;
    diagnostics.lastFaultCode = FaultLog_IsValid()
        ? record->faultCode : FAULT_CODE_NONE;
    diagnostics.lastAdcValue = 0U;
    diagnostics.lastDacValue = 0U;
    diagnostics.watchdogResetDetected =
        ((resetFlags & RCC_CSR_IWDGRSTF) != 0U) ? 1U : 0U;
    diagnostics.retainedFaultAvailable = FaultLog_IsValid() ? 1U : 0U;
    diagnostics.reserved = 0U;

    RCC->CSR |= RCC_CSR_RMVF;
}

void SystemDiagnostics_RecordTimerExecution(void)
{
    diagnostics.timerExecutionCount =
        SaturatingIncrement(diagnostics.timerExecutionCount);
}

void SystemDiagnostics_RecordADC(uint16_t value)
{
    diagnostics.adcConversionCount =
        SaturatingIncrement(diagnostics.adcConversionCount);
    diagnostics.lastAdcValue = value;
}

void SystemDiagnostics_RecordDAC(uint16_t value)
{
    diagnostics.lastDacValue = value;
}

void SystemDiagnostics_RecordFault(FaultCode_t faultCode)
{
    diagnostics.lastFaultCode = (uint32_t)faultCode;
}

void SystemDiagnostics_UpdateCommunication(uint32_t uartErrors,
                                           uint32_t dmaErrors,
                                           uint32_t overruns,
                                           uint32_t droppedBuffers,
                                           uint32_t recoveries,
                                           uint32_t validPackets,
                                           uint32_t crcErrors,
                                           uint32_t formatErrors)
{
    diagnostics.uartErrorCount = uartErrors;
    diagnostics.dmaErrorCount = dmaErrors;
    diagnostics.uartOverrunCount = overruns;
    diagnostics.droppedBufferCount = droppedBuffers;
    diagnostics.uartRecoveryCount = recoveries;
    diagnostics.validPacketCount = validPackets;
    diagnostics.crcErrorCount = crcErrors;
    diagnostics.formatErrorCount = formatErrors;
}

const volatile SystemDiagnostics_t *SystemDiagnostics_Get(void)
{
    return &diagnostics;
}
