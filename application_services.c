#include "application_services.h"

#include "adc_driver.h"
#include "app_commands.h"
#include "board_gpio.h"
#include "boot_metadata.h"
#include "dac_driver.h"
#include "dac_waveform.h"
#include "fault_log.h"
#include "system_control.h"
#include "system_diagnostics.h"
#include "uart_dma_driver.h"
#include "uart_protocol.h"
#include "watchdog_driver.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define UART_RESPONSE_TIMEOUT_CYCLES 2000000UL

typedef enum {
    RECOVERY_WAIT_FIRST_HIGH = 0U,
    RECOVERY_WAIT_LOW,
    RECOVERY_WAIT_FINAL_HIGH
} RecoveryState_t;

static UART_ProtocolParser_t uartProtocolParser;
static PersistentConfig_t *activeConfig;
static RecoveryState_t recoveryState;
static volatile bool adcSampleRequested;

static void RefreshCommunicationDiagnostics(void)
{
    const UART_DMA_Stats_t *dmaStats = UART_DMA_RX_GetStats();
    const UART_ProtocolStats_t *protocolStats =
        UART_Protocol_GetStats(&uartProtocolParser);

    SystemDiagnostics_UpdateCommunication(
        dmaStats->uartErrorCount, dmaStats->dmaErrorCount,
        dmaStats->overrunCount, dmaStats->droppedBufferCount,
        dmaStats->recoveryCount, protocolStats->validPackets,
        protocolStats->crcErrors, protocolStats->formatErrors);
}

static uint16_t ReadU16(const uint8_t *data)
{
    return (uint16_t)data[0] | ((uint16_t)data[1] << 8U);
}

static uint32_t ReadU32(const uint8_t *data)
{
    return (uint32_t)data[0] | ((uint32_t)data[1] << 8U)
         | ((uint32_t)data[2] << 16U) | ((uint32_t)data[3] << 24U);
}

static void WriteU16(uint8_t *data, uint16_t value)
{
    data[0] = (uint8_t)value;
    data[1] = (uint8_t)(value >> 8U);
}

static void WriteU32(uint8_t *data, uint32_t value)
{
    data[0] = (uint8_t)value;
    data[1] = (uint8_t)(value >> 8U);
    data[2] = (uint8_t)(value >> 16U);
    data[3] = (uint8_t)(value >> 24U);
}

static void SendResponse(uint8_t command, AppStatus_t status,
                         const uint8_t *payload, uint16_t payloadLength)
{
    uint8_t responsePayload[UART_PROTOCOL_MAX_PAYLOAD];
    uint8_t frame[UART_PROTOCOL_MAX_FRAME_SIZE];
    size_t frameLength;
    uint16_t index;

    if (payloadLength + 1U > UART_PROTOCOL_MAX_PAYLOAD) {
        return;
    }
    responsePayload[0] = (uint8_t)status;
    for (index = 0U; index < payloadLength; ++index) {
        responsePayload[index + 1U] = payload[index];
    }
    frameLength = UART_Protocol_Encode(command | APP_RESPONSE_BIT,
                                       responsePayload,
                                       payloadLength + 1U,
                                       frame, sizeof(frame));
    if (frameLength != 0U) {
        (void)UART2_Write(frame, frameLength, UART_RESPONSE_TIMEOUT_CYCLES);
    }
}

static void SendDiagnostics(uint8_t command)
{
    RefreshCommunicationDiagnostics();
    const volatile SystemDiagnostics_t *d = SystemDiagnostics_Get();
    uint8_t payload[56U];
    uint32_t values[12U];
    uint32_t index;

    values[0] = d->resetFlags;
    values[1] = d->timerExecutionCount;
    values[2] = d->adcConversionCount;
    values[3] = d->uartErrorCount;
    values[4] = d->dmaErrorCount;
    values[5] = d->uartOverrunCount;
    values[6] = d->droppedBufferCount;
    values[7] = d->uartRecoveryCount;
    values[8] = d->validPacketCount;
    values[9] = d->crcErrorCount;
    values[10] = d->formatErrorCount;
    values[11] = d->lastFaultCode;
    for (index = 0U; index < 12U; ++index) {
        WriteU32(&payload[index * 4U], values[index]);
    }
    WriteU16(&payload[48], d->lastAdcValue);
    WriteU16(&payload[50], d->lastDacValue);
    payload[52] = d->watchdogResetDetected;
    payload[53] = d->retainedFaultAvailable;
    payload[54] = 0U;
    payload[55] = 0U;
    SendResponse(command, APP_STATUS_OK, payload, sizeof(payload));
}

static void SerializeConfig(uint8_t payload[20U],
                            const PersistentConfig_t *config)
{
    WriteU32(&payload[0], config->uartBaudRate);
    WriteU32(&payload[4], config->watchdogTimeoutMs);
    WriteU16(&payload[8], config->dacMinimum);
    WriteU16(&payload[10], config->dacMaximum);
    WriteU16(&payload[12], (uint16_t)config->adcOffset);
    WriteU16(&payload[14], config->adcGainQ15);
    payload[16] = config->gpioOutputDefaults;
    payload[17] = 0U;
    payload[18] = 0U;
    payload[19] = 0U;
}

static bool DeserializeConfig(PersistentConfig_t *config,
                              const uint8_t *payload, uint16_t length)
{
    if ((config == NULL) || (payload == NULL) || (length != 20U)) {
        return false;
    }
    config->uartBaudRate = ReadU32(&payload[0]);
    config->watchdogTimeoutMs = ReadU32(&payload[4]);
    config->dacMinimum = ReadU16(&payload[8]);
    config->dacMaximum = ReadU16(&payload[10]);
    config->adcOffset = (int16_t)ReadU16(&payload[12]);
    config->adcGainQ15 = ReadU16(&payload[14]);
    config->gpioOutputDefaults = payload[16];
    config->reserved[0] = 0U;
    config->reserved[1] = 0U;
    config->reserved[2] = 0U;
    return PersistentConfig_IsValid(config);
}

static AppStatus_t ConfigureWaveform(const uint8_t *payload, uint16_t length)
{
    DAC_WaveformType_t type;
    uint32_t sampleRate;
    uint16_t amplitude;
    uint16_t offset;
    uint16_t samples;
    bool loaded;

    if (length != 11U) {
        return APP_STATUS_INVALID_LENGTH;
    }
    type = (DAC_WaveformType_t)payload[0];
    sampleRate = ReadU32(&payload[1]);
    amplitude = ReadU16(&payload[5]);
    offset = ReadU16(&payload[7]);
    samples = ReadU16(&payload[9]);
    DAC_Waveform_Stop();
    if (!DAC_Waveform_SetSampleRate(sampleRate)) {
        return APP_STATUS_INVALID_VALUE;
    }
    if (type == DAC_WAVEFORM_SINE) {
        loaded = DAC_Waveform_LoadSine(amplitude, offset, samples);
    } else if (type == DAC_WAVEFORM_TRIANGLE) {
        loaded = DAC_Waveform_LoadTriangle(amplitude, offset, samples);
    } else {
        return APP_STATUS_INVALID_VALUE;
    }
    return loaded ? APP_STATUS_OK : APP_STATUS_INVALID_VALUE;
}

static AppStatus_t LoadArbitrary(const uint8_t *payload, uint16_t length)
{
    uint16_t offset;
    uint16_t count;
    uint16_t samples[30U];
    uint16_t index;
    bool finalChunk;

    if ((length < 5U) || (((length - 3U) & 1U) != 0U)) {
        return APP_STATUS_INVALID_LENGTH;
    }
    offset = ReadU16(payload);
    finalChunk = (payload[2] & 1U) != 0U;
    count = (length - 3U) / 2U;
    if (count > 30U) {
        return APP_STATUS_INVALID_LENGTH;
    }
    for (index = 0U; index < count; ++index) {
        samples[index] = ReadU16(&payload[3U + index * 2U]);
    }
    return DAC_Waveform_LoadArbitrary(offset, samples, count, finalChunk)
        ? APP_STATUS_OK : APP_STATUS_INVALID_VALUE;
}

static void ProcessPacket(const UART_ProtocolPacketView_t *packet)
{
    AppStatus_t status = APP_STATUS_OK;

    switch ((AppCommand_t)packet->command) {
    case APP_COMMAND_SET_DAC_12BIT:
        if (packet->payloadLength != 2U) {
            status = APP_STATUS_INVALID_LENGTH;
        } else {
            DAC_Waveform_Stop();
            DAC2_Write12Bit(ReadU16(packet->payload));
        }
        break;
    case APP_COMMAND_GPIO_WRITE:
        if (packet->payloadLength != 2U) {
            status = APP_STATUS_INVALID_LENGTH;
        } else if (!BoardGPIO_WriteOutput(packet->payload[0],
                                           packet->payload[1] != 0U)) {
            status = APP_STATUS_INVALID_VALUE;
        }
        break;
    case APP_COMMAND_ADC_SAMPLE_NOW:
        if (packet->payloadLength != 0U) {
            status = APP_STATUS_INVALID_LENGTH;
        } else {
            adcSampleRequested = true;
        }
        break;
    case APP_COMMAND_GET_STATUS:
        if (packet->payloadLength == 0U) {
            SendDiagnostics(packet->command);
            return;
        }
        status = APP_STATUS_INVALID_LENGTH;
        break;
    case APP_COMMAND_GET_CONFIG:
        if ((packet->payloadLength == 0U) && (activeConfig != NULL)) {
            uint8_t configPayload[20U];
            SerializeConfig(configPayload, activeConfig);
            SendResponse(packet->command, APP_STATUS_OK,
                         configPayload, sizeof(configPayload));
            return;
        }
        status = APP_STATUS_INVALID_LENGTH;
        break;
    case APP_COMMAND_SET_CONFIG:
        if (activeConfig == NULL) {
            status = APP_STATUS_HARDWARE_ERROR;
        } else {
            PersistentConfig_t candidate;
            if (!DeserializeConfig(&candidate, packet->payload,
                                   packet->payloadLength)) {
                status = APP_STATUS_INVALID_VALUE;
            } else {
                *activeConfig = candidate;
                DAC2_SetLimits(candidate.dacMinimum, candidate.dacMaximum);
            }
        }
        break;
    case APP_COMMAND_SAVE_CONFIG:
        if ((packet->payloadLength != 0U) || (activeConfig == NULL)) {
            status = APP_STATUS_INVALID_LENGTH;
        } else {
            IWDG_Refresh();
            status = PersistentConfig_Save(activeConfig)
                ? APP_STATUS_OK : APP_STATUS_STORAGE_ERROR;
        }
        break;
    case APP_COMMAND_DAC_WAVE_CONFIG:
        status = ConfigureWaveform(packet->payload, packet->payloadLength);
        break;
    case APP_COMMAND_DAC_WAVE_DATA:
        status = LoadArbitrary(packet->payload, packet->payloadLength);
        break;
    case APP_COMMAND_DAC_WAVE_START:
        if (packet->payloadLength != 1U) {
            status = APP_STATUS_INVALID_LENGTH;
        } else if (!DAC_Waveform_Start(
                       (DAC_WaveformType_t)packet->payload[0])) {
            status = APP_STATUS_HARDWARE_ERROR;
        }
        break;
    case APP_COMMAND_DAC_WAVE_STOP:
        if (packet->payloadLength != 0U) {
            status = APP_STATUS_INVALID_LENGTH;
        } else {
            DAC_Waveform_Stop();
        }
        break;
    case APP_COMMAND_GET_FAULT_LOG:
        if (packet->payloadLength != 0U) {
            status = APP_STATUS_INVALID_LENGTH;
        } else if (FaultLog_IsValid()) {
            const volatile FaultLog_Record_t *record = FaultLog_GetRecord();
            uint8_t faultPayload[24U];
            WriteU32(&faultPayload[0], record->faultCode);
            WriteU32(&faultPayload[4], record->exceptionNumber);
            WriteU32(&faultPayload[8], record->stackedPc);
            WriteU32(&faultPayload[12], record->stackedLr);
            WriteU32(&faultPayload[16], record->cfsr);
            WriteU32(&faultPayload[20], record->hfsr);
            SendResponse(packet->command, APP_STATUS_OK,
                         faultPayload, sizeof(faultPayload));
            return;
        } else {
            status = APP_STATUS_INVALID_VALUE;
        }
        break;
    default:
        status = APP_STATUS_INVALID_COMMAND;
        break;
    }
    SendResponse(packet->command, status, NULL, 0U);
}

static void UpdateRecoverySwitch(void)
{
    bool high = BoardGPIO_ReadRecoverySwitch();

    if (recoveryState == RECOVERY_WAIT_FIRST_HIGH) {
        if (high) {
            recoveryState = RECOVERY_WAIT_LOW;
        }
    } else if (recoveryState == RECOVERY_WAIT_LOW) {
        if (!high) {
            recoveryState = RECOVERY_WAIT_FINAL_HIGH;
        }
    } else if (high) {
        FaultLog_RecordRecoveryRequest(FAULT_CODE_RECOVERY_SWITCH);
        SystemControl_Reset();
    } else {
        recoveryState = RECOVERY_WAIT_FIRST_HIGH;
    }
}

void ApplicationServices_Init(PersistentConfig_t *config)
{
    UART_Protocol_Init(&uartProtocolParser);
    activeConfig = config;
    recoveryState = RECOVERY_WAIT_FIRST_HIGH;
    adcSampleRequested = false;
}

void Timer_Service(void)
{
    UART_DMA_BufferView_t views[UART_DMA_MAX_VIEWS_PER_READ];
    size_t viewCount;
    size_t viewIndex;

    SystemDiagnostics_RecordTimerExecution();
    BootMetadata_ServiceHealthyApplication(
        SystemDiagnostics_Get()->timerExecutionCount);
    viewCount = UART_DMA_RX_ReadAvailable(views);
    if (UART_DMA_RX_TakeRecoveryEvent()) {
        UART_Protocol_Reset(&uartProtocolParser);
        SystemDiagnostics_RecordFault(FAULT_CODE_UART_DMA);
    }

    for (viewIndex = 0U; viewIndex < viewCount; ++viewIndex) {
        size_t byteIndex;
        for (byteIndex = 0U; byteIndex < views[viewIndex].length; ++byteIndex) {
            UART_ProtocolPacketView_t packet;
            if (UART_Protocol_ConsumeByte(
                    &uartProtocolParser,
                    views[viewIndex].data[byteIndex],
                    &packet) == UART_PROTOCOL_PACKET_READY) {
                ProcessPacket(&packet);
            }
        }
    }

    RefreshCommunicationDiagnostics();
    if (!DAC_Waveform_IsHealthy()) {
        DAC_Waveform_Stop();
        SystemDiagnostics_RecordFault(FAULT_CODE_DAC_DMA);
    }
    UpdateRecoverySwitch();
}

void ADC_Service(uint16_t conversionResult)
{
    int32_t calibrated = conversionResult;

    if (activeConfig != NULL) {
        calibrated += activeConfig->adcOffset;
        calibrated = (calibrated * activeConfig->adcGainQ15) / 32768;
    }
    if (calibrated < 0) {
        calibrated = 0;
    } else if (calibrated > 4095) {
        calibrated = 4095;
    }
    SystemDiagnostics_RecordADC((uint16_t)calibrated);
    if (adcSampleRequested) {
        adcSampleRequested = false;
        ADC1_StartConversion();
    }
}
