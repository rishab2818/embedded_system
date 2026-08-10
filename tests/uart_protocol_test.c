#include "hardware_crc.h"
#include "uart_protocol.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

static uint32_t ReferenceCRC(const uint8_t *data, size_t length)
{
    uint32_t crc = 0xFFFFFFFFUL;
    size_t offset = 0U;

    while (offset < length) {
        uint32_t word = 0U;
        uint32_t byteIndex;
        uint32_t bit;

        for (byteIndex = 0U; byteIndex < 4U; ++byteIndex) {
            word <<= 8U;
            if (offset < length) {
                word |= data[offset++];
            }
        }
        crc ^= word;
        for (bit = 0U; bit < 32U; ++bit) {
            crc = ((crc & 0x80000000UL) != 0U)
                ? (crc << 1U) ^ 0x04C11DB7UL
                : crc << 1U;
        }
    }
    return crc;
}

int main(void)
{
    UART_ProtocolParser_t parser;
    UART_ProtocolPacketView_t packet;
    const uint8_t payload[3U] = {0x80U, 0x34U, 0x12U};
    uint8_t frame[UART_PROTOCOL_MAX_FRAME_SIZE];
    size_t frameLength;
    size_t index;
    uint32_t readyCount = 0U;

    HardwareCRC_Init();
    assert(HardwareCRC_CalculateBytes(payload, sizeof(payload))
           == ReferenceCRC(payload, sizeof(payload)));

    UART_Protocol_Init(&parser);
    frameLength = UART_Protocol_Encode(0x01U, payload, sizeof(payload),
                                       frame, sizeof(frame));
    assert(frameLength == UART_PROTOCOL_HEADER_SIZE + sizeof(payload)
                          + UART_PROTOCOL_CRC_SIZE);

    for (index = 0U; index < frameLength; ++index) {
        if (UART_Protocol_ConsumeByte(&parser, frame[index], &packet)
            == UART_PROTOCOL_PACKET_READY) {
            ++readyCount;
            assert(packet.command == 0x01U);
            assert(packet.payloadLength == sizeof(payload));
            assert(packet.payload[0] == payload[0]);
            assert(packet.payload[1] == payload[1]);
            assert(packet.payload[2] == payload[2]);
        }
    }
    assert(readyCount == 1U);
    assert(UART_Protocol_GetStats(&parser)->validPackets == 1U);

    frame[frameLength - 1U] ^= 0x01U;
    for (index = 0U; index < frameLength; ++index) {
        assert(UART_Protocol_ConsumeByte(&parser, frame[index], &packet)
               == UART_PROTOCOL_NO_PACKET);
    }
    assert(UART_Protocol_GetStats(&parser)->crcErrors == 1U);

    /* Parser must recover and accept the next intact frame. */
    frame[frameLength - 1U] ^= 0x01U;
    for (index = 0U; index < frameLength; ++index) {
        (void)UART_Protocol_ConsumeByte(&parser, frame[index], &packet);
    }
    assert(UART_Protocol_GetStats(&parser)->validPackets == 2U);
    return 0;
}
