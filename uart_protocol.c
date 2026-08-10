#include "uart_protocol.h"

#include "hardware_crc.h"

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    PARSER_WAIT_SYNC_1 = 0,
    PARSER_WAIT_SYNC_2,
    PARSER_READ_VERSION,
    PARSER_READ_COMMAND,
    PARSER_READ_LENGTH_LOW,
    PARSER_READ_LENGTH_HIGH,
    PARSER_READ_PAYLOAD,
    PARSER_READ_CRC_0,
    PARSER_READ_CRC_1,
    PARSER_READ_CRC_2,
    PARSER_READ_CRC_3
} ParserState_t;

static void Parser_ResetState(UART_ProtocolParser_t *parser,
                              bool syncOneSeen)
{
    parser->state = syncOneSeen ? PARSER_WAIT_SYNC_2 : PARSER_WAIT_SYNC_1;
    parser->command = 0U;
    parser->payloadLength = 0U;
    parser->payloadIndex = 0U;
    parser->receivedCrc = 0U;
}

static uint32_t Parser_CalculateCRC(const UART_ProtocolParser_t *parser)
{
    uint8_t crcInput[4U + UART_PROTOCOL_MAX_PAYLOAD];
    uint16_t index;

    crcInput[0] = UART_PROTOCOL_VERSION;
    crcInput[1] = parser->command;
    crcInput[2] = (uint8_t)(parser->payloadLength & 0xFFU);
    crcInput[3] = (uint8_t)(parser->payloadLength >> 8U);
    for (index = 0U; index < parser->payloadLength; ++index) {
        crcInput[4U + index] = parser->payload[index];
    }
    return HardwareCRC_CalculateBytes(crcInput,
                                       4U + parser->payloadLength);
}

void UART_Protocol_Init(UART_ProtocolParser_t *parser)
{
    size_t index;

    if (parser == NULL) {
        return;
    }

    for (index = 0U; index < sizeof(*parser); ++index) {
        ((uint8_t *)parser)[index] = 0U;
    }
    Parser_ResetState(parser, false);
}

void UART_Protocol_Reset(UART_ProtocolParser_t *parser)
{
    if (parser != NULL) {
        ++parser->stats.formatErrors;
        Parser_ResetState(parser, false);
    }
}

UART_ProtocolResult_t UART_Protocol_ConsumeByte(
    UART_ProtocolParser_t *parser,
    uint8_t byte,
    UART_ProtocolPacketView_t *packet)
{
    if ((parser == NULL) || (packet == NULL)) {
        return UART_PROTOCOL_NO_PACKET;
    }

    ++parser->stats.bytesReceived;

    switch ((ParserState_t)parser->state) {
    case PARSER_WAIT_SYNC_1:
        if (byte == UART_PROTOCOL_SYNC_1) {
            parser->state = PARSER_WAIT_SYNC_2;
        }
        break;

    case PARSER_WAIT_SYNC_2:
        if (byte == UART_PROTOCOL_SYNC_2) {
            parser->state = PARSER_READ_VERSION;
        } else if (byte != UART_PROTOCOL_SYNC_1) {
            parser->state = PARSER_WAIT_SYNC_1;
        }
        break;

    case PARSER_READ_VERSION:
        if (byte != UART_PROTOCOL_VERSION) {
            ++parser->stats.formatErrors;
            Parser_ResetState(parser, byte == UART_PROTOCOL_SYNC_1);
        } else {
            parser->state = PARSER_READ_COMMAND;
        }
        break;

    case PARSER_READ_COMMAND:
        parser->command = byte;
        parser->state = PARSER_READ_LENGTH_LOW;
        break;

    case PARSER_READ_LENGTH_LOW:
        parser->payloadLength = byte;
        parser->state = PARSER_READ_LENGTH_HIGH;
        break;

    case PARSER_READ_LENGTH_HIGH:
        parser->payloadLength |= (uint16_t)byte << 8U;
        if (parser->payloadLength > UART_PROTOCOL_MAX_PAYLOAD) {
            ++parser->stats.formatErrors;
            Parser_ResetState(parser, byte == UART_PROTOCOL_SYNC_1);
        } else if (parser->payloadLength == 0U) {
            parser->state = PARSER_READ_CRC_0;
        } else {
            parser->payloadIndex = 0U;
            parser->state = PARSER_READ_PAYLOAD;
        }
        break;

    case PARSER_READ_PAYLOAD:
        parser->payload[parser->payloadIndex++] = byte;
        if (parser->payloadIndex == parser->payloadLength) {
            parser->state = PARSER_READ_CRC_0;
        }
        break;

    case PARSER_READ_CRC_0:
        parser->receivedCrc = byte;
        parser->state = PARSER_READ_CRC_1;
        break;

    case PARSER_READ_CRC_1:
        parser->receivedCrc |= (uint32_t)byte << 8U;
        parser->state = PARSER_READ_CRC_2;
        break;

    case PARSER_READ_CRC_2:
        parser->receivedCrc |= (uint32_t)byte << 16U;
        parser->state = PARSER_READ_CRC_3;
        break;

    case PARSER_READ_CRC_3:
        parser->receivedCrc |= (uint32_t)byte << 24U;
        if (parser->receivedCrc == Parser_CalculateCRC(parser)) {
            packet->command = parser->command;
            packet->payload = parser->payload;
            packet->payloadLength = parser->payloadLength;
            ++parser->stats.validPackets;
            Parser_ResetState(parser, false);
            return UART_PROTOCOL_PACKET_READY;
        }
        ++parser->stats.crcErrors;
        Parser_ResetState(parser, byte == UART_PROTOCOL_SYNC_1);
        break;

    default:
        ++parser->stats.formatErrors;
        Parser_ResetState(parser, byte == UART_PROTOCOL_SYNC_1);
        break;
    }

    return UART_PROTOCOL_NO_PACKET;
}

const UART_ProtocolStats_t *UART_Protocol_GetStats(
    const UART_ProtocolParser_t *parser)
{
    return (parser == NULL) ? NULL : &parser->stats;
}

size_t UART_Protocol_Encode(uint8_t command,
                            const uint8_t *payload,
                            uint16_t payloadLength,
                            uint8_t *frame,
                            size_t frameCapacity)
{
    uint32_t crc;
    size_t frameLength = UART_PROTOCOL_HEADER_SIZE
                       + payloadLength + UART_PROTOCOL_CRC_SIZE;
    uint16_t index;

    if ((frame == NULL)
        || ((payload == NULL) && (payloadLength != 0U))
        || (payloadLength > UART_PROTOCOL_MAX_PAYLOAD)
        || (frameCapacity < frameLength)) {
        return 0U;
    }

    frame[0] = UART_PROTOCOL_SYNC_1;
    frame[1] = UART_PROTOCOL_SYNC_2;
    frame[2] = UART_PROTOCOL_VERSION;
    frame[3] = command;
    frame[4] = (uint8_t)(payloadLength & 0xFFU);
    frame[5] = (uint8_t)(payloadLength >> 8U);
    for (index = 0U; index < payloadLength; ++index) {
        frame[UART_PROTOCOL_HEADER_SIZE + index] = payload[index];
    }

    crc = HardwareCRC_CalculateBytes(&frame[2], 4U + payloadLength);
    frame[UART_PROTOCOL_HEADER_SIZE + payloadLength] = (uint8_t)crc;
    frame[UART_PROTOCOL_HEADER_SIZE + payloadLength + 1U] =
        (uint8_t)(crc >> 8U);
    frame[UART_PROTOCOL_HEADER_SIZE + payloadLength + 2U] =
        (uint8_t)(crc >> 16U);
    frame[UART_PROTOCOL_HEADER_SIZE + payloadLength + 3U] =
        (uint8_t)(crc >> 24U);
    return frameLength;
}
