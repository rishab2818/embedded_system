#include "bootloader.h"

#include "boot_metadata.h"
#include "bootloader_uart.h"
#include "flash_driver.h"
#include "hardware_crc.h"
#include "memory_layout.h"
#include "stm32f4xx_map.h"
#include "system_control.h"
#include "uart_protocol.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BOOT_UART_TIMEOUT       2000000UL
#define BOOT_TRIAL_ATTEMPTS     3U
#define BOOT_CMD_BEGIN          0x40U
#define BOOT_CMD_DATA           0x41U
#define BOOT_CMD_FINALIZE       0x42U
#define BOOT_CMD_STATUS         0x43U
#define BOOT_RESPONSE_BIT       0x80U

typedef enum {
    BOOT_STATUS_OK = 0U,
    BOOT_STATUS_BAD_COMMAND = 1U,
    BOOT_STATUS_BAD_LENGTH = 2U,
    BOOT_STATUS_BAD_VALUE = 3U,
    BOOT_STATUS_FLASH_ERROR = 4U,
    BOOT_STATUS_CRC_ERROR = 5U,
    BOOT_STATUS_ROLLBACK_REJECTED = 6U,
    BOOT_STATUS_SEQUENCE_ERROR = 7U
} BootStatus_t;

typedef struct {
    bool active;
    uint32_t version;
    uint32_t size;
    uint32_t expectedCRC;
    uint32_t receivedBytes;
} UpdateContext_t;

static UpdateContext_t update;

static uint32_t ReadU32(const uint8_t *data)
{
    return (uint32_t)data[0] | ((uint32_t)data[1] << 8U)
         | ((uint32_t)data[2] << 16U) | ((uint32_t)data[3] << 24U);
}

static void WriteU32(uint8_t *data, uint32_t value)
{
    data[0] = (uint8_t)value;
    data[1] = (uint8_t)(value >> 8U);
    data[2] = (uint8_t)(value >> 16U);
    data[3] = (uint8_t)(value >> 24U);
}

static bool ImageVectorsValid(uint32_t address, uint32_t size)
{
    const uint32_t *vectors = (const uint32_t *)(uintptr_t)address;
    uint32_t initialStack = vectors[0];
    uint32_t resetHandler = vectors[1] & ~1UL;

    return (size >= 8U)
        && (initialStack >= 0x20000000UL)
        && (initialStack <= 0x20020000UL)
        && ((vectors[1] & 1U) != 0U)
        && (resetHandler >= address)
        && (resetHandler < address + size);
}

static bool ImageValid(uint32_t address, uint32_t size, uint32_t crc)
{
    return (size > 0U) && (size <= APPLICATION_SLOT_SIZE_BYTES)
        && ((size & 3U) == 0U) && ImageVectorsValid(address, size)
        && (HardwareCRC_CalculateBytes(
                (const uint8_t *)(uintptr_t)address, size) == crc);
}

static bool CopySlot(uint32_t source, uint32_t destination,
                     uint32_t size, uint8_t destinationSector)
{
    uint32_t offset;

    if ((size == 0U) || (size > APPLICATION_SLOT_SIZE_BYTES)
        || ((size & 3U) != 0U)
        || !Flash_EraseSector(destinationSector)) {
        return false;
    }
    for (offset = 0U; offset < size; offset += 256U) {
        uint32_t bytes = size - offset;
        if (bytes > 256U) {
            bytes = 256U;
        }
        if (!Flash_ProgramWords(
                destination + offset,
                (const uint32_t *)(uintptr_t)(source + offset),
                bytes / 4U)) {
            return false;
        }
    }
    return true;
}

static void JumpToApplication(void) __attribute__((noreturn));
static void JumpToApplication(void)
{
    const uint32_t *vectors =
        (const uint32_t *)(uintptr_t)APPLICATION_ACTIVE_ADDRESS;
    uint32_t stackPointer = vectors[0];
    void (*resetHandler)(void) = (void (*)(void))(uintptr_t)vectors[1];

#if defined(__arm__) || defined(__thumb__)
    __asm volatile ("cpsid i" ::: "memory");
#endif
    SCB->VTOR = APPLICATION_ACTIVE_ADDRESS;
#if defined(__arm__) || defined(__thumb__)
    __asm volatile (
        "msr msp, %0\n"
        "cpsie i\n"
        "bx %1\n"
        :: "r" (stackPointer), "r" (resetHandler) : "memory");
    __builtin_unreachable();
#else
    (void)stackPointer;
    resetHandler();
#endif
    while (1) {
    }
}

static void SendResponse(uint8_t command, BootStatus_t status,
                         const uint8_t *payload, uint16_t payloadLength)
{
    uint8_t response[UART_PROTOCOL_MAX_PAYLOAD];
    uint8_t frame[UART_PROTOCOL_MAX_FRAME_SIZE];
    size_t length;
    uint16_t index;

    response[0] = (uint8_t)status;
    for (index = 0U; index < payloadLength; ++index) {
        response[index + 1U] = payload[index];
    }
    length = UART_Protocol_Encode(command | BOOT_RESPONSE_BIT,
                                  response, payloadLength + 1U,
                                  frame, sizeof(frame));
    (void)BootUART_Write(frame, length, BOOT_UART_TIMEOUT);
}

static BootStatus_t BeginUpdate(const UART_ProtocolPacketView_t *packet,
                                const BootMetadata_t *metadata)
{
    if (packet->payloadLength != 12U) {
        return BOOT_STATUS_BAD_LENGTH;
    }
    update.version = ReadU32(&packet->payload[0]);
    update.size = ReadU32(&packet->payload[4]);
    update.expectedCRC = ReadU32(&packet->payload[8]);
    if ((update.version < metadata->minimumVersion)
        || (update.version <= metadata->activeVersion)) {
        return BOOT_STATUS_ROLLBACK_REJECTED;
    }
    if ((update.size == 0U) || (update.size > APPLICATION_SLOT_SIZE_BYTES)
        || ((update.size & 3U) != 0U)) {
        return BOOT_STATUS_BAD_VALUE;
    }
    if (!Flash_EraseSector(APPLICATION_STAGING_SECTOR)) {
        return BOOT_STATUS_FLASH_ERROR;
    }
    update.receivedBytes = 0U;
    update.active = true;
    return BOOT_STATUS_OK;
}

static BootStatus_t ProgramData(const UART_ProtocolPacketView_t *packet)
{
    uint32_t offset;
    uint32_t dataLength;

    if (!update.active || (packet->payloadLength < 8U)) {
        return BOOT_STATUS_SEQUENCE_ERROR;
    }
    offset = ReadU32(packet->payload);
    dataLength = packet->payloadLength - 4U;
    if ((offset != update.receivedBytes) || ((dataLength & 3U) != 0U)
        || (offset + dataLength > update.size)) {
        return BOOT_STATUS_BAD_VALUE;
    }
    if (!Flash_ProgramWords(APPLICATION_STAGING_ADDRESS + offset,
                            (const uint32_t *)&packet->payload[4],
                            dataLength / 4U)) {
        return BOOT_STATUS_FLASH_ERROR;
    }
    update.receivedBytes += dataLength;
    return BOOT_STATUS_OK;
}

static BootStatus_t FinalizeUpdate(BootMetadata_t *metadata)
{
    bool oldActiveValid;

    if (!update.active || (update.receivedBytes != update.size)) {
        return BOOT_STATUS_SEQUENCE_ERROR;
    }
    if (!ImageValid(APPLICATION_STAGING_ADDRESS,
                    update.size, update.expectedCRC)) {
        update.active = false;
        return BOOT_STATUS_CRC_ERROR;
    }

    oldActiveValid = ImageValid(APPLICATION_ACTIVE_ADDRESS,
                                metadata->activeSize,
                                metadata->activeCRC);
    if (oldActiveValid) {
        if (!CopySlot(APPLICATION_ACTIVE_ADDRESS,
                      APPLICATION_ROLLBACK_ADDRESS,
                      metadata->activeSize,
                      APPLICATION_ROLLBACK_SECTOR)) {
            return BOOT_STATUS_FLASH_ERROR;
        }
        metadata->rollbackVersion = metadata->activeVersion;
        metadata->rollbackSize = metadata->activeSize;
        metadata->rollbackCRC = metadata->activeCRC;
    } else {
        metadata->rollbackVersion = 0U;
        metadata->rollbackSize = 0U;
        metadata->rollbackCRC = 0U;
    }

    /*
     * Commit the recovery description before erasing the active sector. If
     * power fails during installation, the next boot can restore rollback.
     */
    metadata->state = BOOT_STATE_RECOVERY_REQUESTED;
    if (!BootMetadata_Save(metadata)) {
        return BOOT_STATUS_FLASH_ERROR;
    }

    if (!CopySlot(APPLICATION_STAGING_ADDRESS,
                  APPLICATION_ACTIVE_ADDRESS,
                  update.size, APPLICATION_ACTIVE_SECTOR)) {
        return BOOT_STATUS_FLASH_ERROR;
    }
    metadata->activeVersion = update.version;
    metadata->activeSize = update.size;
    metadata->activeCRC = update.expectedCRC;
    metadata->state = BOOT_STATE_TRIAL;
    metadata->trialAttemptsRemaining = BOOT_TRIAL_ATTEMPTS;
    if (!BootMetadata_Save(metadata)) {
        return BOOT_STATUS_FLASH_ERROR;
    }
    update.active = false;
    return BOOT_STATUS_OK;
}

static bool RestoreRollback(BootMetadata_t *metadata)
{
    if (!ImageValid(APPLICATION_ROLLBACK_ADDRESS,
                    metadata->rollbackSize, metadata->rollbackCRC)
        || !CopySlot(APPLICATION_ROLLBACK_ADDRESS,
                     APPLICATION_ACTIVE_ADDRESS,
                     metadata->rollbackSize,
                     APPLICATION_ACTIVE_SECTOR)) {
        return false;
    }
    metadata->activeVersion = metadata->rollbackVersion;
    metadata->activeSize = metadata->rollbackSize;
    metadata->activeCRC = metadata->rollbackCRC;
    metadata->state = BOOT_STATE_STABLE;
    metadata->trialAttemptsRemaining = 0U;
    return BootMetadata_Save(metadata);
}

static void UpdateLoop(BootMetadata_t *metadata) __attribute__((noreturn));
static void UpdateLoop(BootMetadata_t *metadata)
{
    UART_ProtocolParser_t parser;

    UART_Protocol_Init(&parser);
    update = (UpdateContext_t){0};
    while (1) {
        uint8_t byte;
        UART_ProtocolPacketView_t packet;
        BootStatus_t status;

        if (!BootUART_ReadByte(&byte, BOOT_UART_TIMEOUT)) {
            continue;
        }
        if (UART_Protocol_ConsumeByte(&parser, byte, &packet)
            != UART_PROTOCOL_PACKET_READY) {
            continue;
        }

        if (packet.command == BOOT_CMD_BEGIN) {
            status = BeginUpdate(&packet, metadata);
        } else if (packet.command == BOOT_CMD_DATA) {
            status = ProgramData(&packet);
        } else if (packet.command == BOOT_CMD_FINALIZE) {
            status = (packet.payloadLength == 0U)
                ? FinalizeUpdate(metadata) : BOOT_STATUS_BAD_LENGTH;
        } else if (packet.command == BOOT_CMD_STATUS) {
            uint8_t payload[16U];
            WriteU32(&payload[0], metadata->activeVersion);
            WriteU32(&payload[4], metadata->minimumVersion);
            WriteU32(&payload[8], update.receivedBytes);
            WriteU32(&payload[12], update.size);
            SendResponse(packet.command, BOOT_STATUS_OK,
                         payload, sizeof(payload));
            continue;
        } else {
            status = BOOT_STATUS_BAD_COMMAND;
        }
        SendResponse(packet.command, status, NULL, 0U);
        if ((packet.command == BOOT_CMD_FINALIZE)
            && (status == BOOT_STATUS_OK)) {
            SystemControl_Reset();
        }
    }
}

void Bootloader_Run(void)
{
    BootMetadata_t metadata;

    (void)BootMetadata_Load(&metadata);
    if (metadata.state == BOOT_STATE_RECOVERY_REQUESTED) {
        if (ImageValid(APPLICATION_ACTIVE_ADDRESS,
                       metadata.activeSize, metadata.activeCRC)) {
            metadata.state = BOOT_STATE_STABLE;
            if (!BootMetadata_Save(&metadata)) {
                UpdateLoop(&metadata);
            }
        } else if (!RestoreRollback(&metadata)) {
            UpdateLoop(&metadata);
        }
    } else if (metadata.state == BOOT_STATE_TRIAL) {
        if (metadata.trialAttemptsRemaining == 0U) {
            if (!RestoreRollback(&metadata)) {
                UpdateLoop(&metadata);
            }
        } else {
            --metadata.trialAttemptsRemaining;
            if (!BootMetadata_Save(&metadata)) {
                UpdateLoop(&metadata);
            }
        }
    }

    if (ImageValid(APPLICATION_ACTIVE_ADDRESS,
                   metadata.activeSize, metadata.activeCRC)) {
        JumpToApplication();
    }
    if ((metadata.rollbackSize != 0U) && RestoreRollback(&metadata)
        && ImageValid(APPLICATION_ACTIVE_ADDRESS,
                      metadata.activeSize, metadata.activeCRC)) {
        JumpToApplication();
    }
    UpdateLoop(&metadata);
}
