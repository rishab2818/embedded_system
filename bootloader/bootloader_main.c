#include "bootloader.h"
#include "bootloader_uart.h"
#include "hardware_crc.h"
#include "rcc_clock.h"
#include "system_control.h"

#define BOOT_UART_BAUD_RATE 115200UL

int main(void)
{
    SystemControl_EnableFaultHandlers();
    if (!rcc_clock_init()) {
        while (1) {
        }
    }
    HardwareCRC_Init();
    if (!BootUART_Init(BOOT_UART_BAUD_RATE)) {
        while (1) {
        }
    }
    Bootloader_Run();
}
