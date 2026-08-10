#ifndef BOOTLOADER_UART_H
#define BOOTLOADER_UART_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool BootUART_Init(uint32_t baudRate);
bool BootUART_ReadByte(uint8_t *byte, uint32_t timeoutCycles);
bool BootUART_Write(const uint8_t *data, size_t length,
                    uint32_t timeoutCycles);

#endif /* BOOTLOADER_UART_H */
