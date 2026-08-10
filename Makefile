CC := arm-none-eabi-gcc
OBJCOPY := arm-none-eabi-objcopy
CFLAGS := -std=c11 -mcpu=cortex-m4 -mthumb -Os -ffreestanding \
          -ffunction-sections -fdata-sections -Wall -Wextra -Werror -I.
LDFLAGS := -nostartfiles -Wl,--gc-sections

APP_SOURCES := $(wildcard *.c)
BOOT_SOURCES := startup_stm32.c fault_log.c flash_driver.c hardware_crc.c \
                boot_metadata.c gpio_driver.c rcc_clock.c system_control.c \
                uart_protocol.c bootloader/bootloader_uart.c \
                bootloader/bootloader.c bootloader/bootloader_main.c \
                bootloader/bootloader_vector_stubs.c

.PHONY: all app bootloader clean
all: app bootloader

app: build/application.bin
bootloader: build/bootloader.bin

build/application.elf: $(APP_SOURCES) stm32f4xx.ld
	@powershell -NoProfile -Command "New-Item -ItemType Directory -Force build | Out-Null"
	$(CC) $(CFLAGS) $(APP_SOURCES) $(LDFLAGS) -T stm32f4xx.ld -o $@

build/application.bin: build/application.elf
	$(OBJCOPY) -O binary $< $@

build/bootloader.elf: $(BOOT_SOURCES) bootloader/stm32f4xx_bootloader.ld
	@powershell -NoProfile -Command "New-Item -ItemType Directory -Force build | Out-Null"
	$(CC) $(CFLAGS) -Ibootloader $(BOOT_SOURCES) $(LDFLAGS) \
		-T bootloader/stm32f4xx_bootloader.ld -o $@

build/bootloader.bin: build/bootloader.elf
	$(OBJCOPY) -O binary $< $@

clean:
	@powershell -NoProfile -Command "if (Test-Path build) { Remove-Item -Recurse -Force build }"
