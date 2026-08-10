# UART command protocol

All multibyte values are little-endian. USART2 uses 8 data bits, no parity and
one stop bit. The default baud rate is 115200.

## Frame

| Field | Bytes | Value |
|---|---:|---|
| SYNC | 2 | `A5 5A` |
| VERSION | 1 | `01` |
| COMMAND | 1 | command identifier |
| LENGTH | 2 | payload byte count, 0-64 |
| PAYLOAD | LENGTH | command-specific |
| CRC | 4 | STM32 hardware-compatible CRC-32 |

CRC input is `VERSION, COMMAND, LENGTH_LO, LENGTH_HI, PAYLOAD`. Bytes are packed
four at a time in arrival order into a 32-bit word. The last word is padded with
zero bytes. The polynomial is `0x04C11DB7`, initial value `0xFFFFFFFF`, without
reflection or final XOR. CRC bytes on the wire are little-endian.

Responses use `COMMAND | 0x80`. Response payload byte 0 is a status code:
0 success, 1 invalid command, 2 invalid length, 3 invalid value, 4 hardware
error, 5 storage error, or 6 busy.

## Application commands

| Command | Request payload |
|---:|---|
| `01` Set DAC | `value:u16` (12-bit, clamped to configured limits) |
| `02` GPIO write | `output:u8, state:u8`; outputs 0/1 are PD12/PD13 |
| `03` ADC now | empty; requests one additional conversion |
| `04` Get status | empty |
| `05` Get configuration | empty |
| `06` Set configuration | serialized 20-byte configuration |
| `07` Save configuration | empty |
| `08` Wave config | `type:u8, sample_rate:u32, amplitude:u16, offset:u16, samples:u16` |
| `09` Wave data | `sample_offset:u16, final:u8, samples:u16[]` |
| `0A` Wave start | `type:u8` |
| `0B` Wave stop | empty |
| `0C` Get retained fault | empty |

Wave types are 1 sine, 2 triangle, and 3 arbitrary. Baud rate and watchdog
changes become effective after restart; DAC limits apply immediately.

## Bootloader commands

The bootloader uses the same framing and CRC.

| Command | Request payload |
|---:|---|
| `40` Begin | `version:u32, padded_image_size:u32, image_crc:u32` |
| `41` Data | `offset:u32, data[]`; sequential, word-aligned, up to 60 data bytes |
| `42` Finalize | empty |
| `43` Status | empty |

Finalize succeeds only after all bytes are received and the staging image CRC
and vector table are valid. Versions below the stored minimum or not newer than
the active image are rejected.
