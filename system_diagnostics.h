#ifndef SYSTEM_DIAGNOSTICS_H
#define SYSTEM_DIAGNOSTICS_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    FAULT_CODE_NONE = 0U,
    FAULT_CODE_NMI = 1U,
    FAULT_CODE_HARDFAULT = 2U,
    FAULT_CODE_MEMMANAGE = 3U,
    FAULT_CODE_BUSFAULT = 4U,
    FAULT_CODE_USAGEFAULT = 5U,
    FAULT_CODE_UNEXPECTED_IRQ = 6U,
    FAULT_CODE_UART_DMA = 7U,
    FAULT_CODE_ADC_OVERRUN = 8U,
    FAULT_CODE_DAC_DMA = 9U,
    FAULT_CODE_CONFIG = 10U,
    FAULT_CODE_RECOVERY_SWITCH = 11U,
    FAULT_CODE_BOOT_IMAGE = 12U
} FaultCode_t;

typedef struct {
    uint32_t resetFlags;
    uint32_t timerExecutionCount;
    uint32_t adcConversionCount;
    uint32_t uartErrorCount;
    uint32_t dmaErrorCount;
    uint32_t uartOverrunCount;
    uint32_t droppedBufferCount;
    uint32_t uartRecoveryCount;
    uint32_t validPacketCount;
    uint32_t crcErrorCount;
    uint32_t formatErrorCount;
    uint32_t lastFaultCode;
    uint16_t lastAdcValue;
    uint16_t lastDacValue;
    uint8_t watchdogResetDetected;
    uint8_t retainedFaultAvailable;
    uint16_t reserved;
} SystemDiagnostics_t;

void SystemDiagnostics_Init(void);
void SystemDiagnostics_RecordTimerExecution(void);
void SystemDiagnostics_RecordADC(uint16_t value);
void SystemDiagnostics_RecordDAC(uint16_t value);
void SystemDiagnostics_RecordFault(FaultCode_t faultCode);
void SystemDiagnostics_UpdateCommunication(uint32_t uartErrors,
                                           uint32_t dmaErrors,
                                           uint32_t overruns,
                                           uint32_t droppedBuffers,
                                           uint32_t recoveries,
                                           uint32_t validPackets,
                                           uint32_t crcErrors,
                                           uint32_t formatErrors);
const volatile SystemDiagnostics_t *SystemDiagnostics_Get(void);

#endif /* SYSTEM_DIAGNOSTICS_H */
