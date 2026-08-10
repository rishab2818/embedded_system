#ifndef UART_PROTOCOL_H
#define UART_PROTOCOL_H

#include <stddef.h>
#include <stdint.h>

#define UART_PROTOCOL_SYNC_1      0xA5U
#define UART_PROTOCOL_SYNC_2      0x5AU
#define UART_PROTOCOL_VERSION     0x01U
#define UART_PROTOCOL_MAX_PAYLOAD 64U
#define UART_PROTOCOL_HEADER_SIZE 6U
#define UART_PROTOCOL_CRC_SIZE    4U
#define UART_PROTOCOL_MAX_FRAME_SIZE \
    (UART_PROTOCOL_HEADER_SIZE + UART_PROTOCOL_MAX_PAYLOAD + \
     UART_PROTOCOL_CRC_SIZE)

typedef enum {
    UART_PROTOCOL_NO_PACKET = 0,
    UART_PROTOCOL_PACKET_READY
} UART_ProtocolResult_t;

typedef struct {
    uint8_t command;
    const uint8_t *payload;
    uint16_t payloadLength;
} UART_ProtocolPacketView_t;

typedef struct {
    uint32_t bytesReceived;
    uint32_t validPackets;
    uint32_t crcErrors;
    uint32_t formatErrors;
} UART_ProtocolStats_t;

typedef struct {
    uint8_t state;
    uint8_t command;
    uint16_t payloadLength;
    uint16_t payloadIndex;
    uint32_t receivedCrc;
    uint8_t payload[UART_PROTOCOL_MAX_PAYLOAD];
    UART_ProtocolStats_t stats;
} UART_ProtocolParser_t;

void UART_Protocol_Init(UART_ProtocolParser_t *parser);
UART_ProtocolResult_t UART_Protocol_ConsumeByte(
    UART_ProtocolParser_t *parser,
    uint8_t byte,
    UART_ProtocolPacketView_t *packet);
const UART_ProtocolStats_t *UART_Protocol_GetStats(
    const UART_ProtocolParser_t *parser);
void UART_Protocol_Reset(UART_ProtocolParser_t *parser);
size_t UART_Protocol_Encode(uint8_t command,
                            const uint8_t *payload,
                            uint16_t payloadLength,
                            uint8_t *frame,
                            size_t frameCapacity);

#endif /* UART_PROTOCOL_H */
