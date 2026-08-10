# STM32F407 deterministic control firmware

Bare-metal C11 firmware for an STM32F407VET6-class target with 512 KiB Flash,
128 KiB SRAM, an 8 MHz HSE, and a 3.3 V programming supply.

This repository is a complete deterministic embedded platform rather than a
collection of isolated peripheral examples. It contains:

- a protected UART firmware-update bootloader;
- a watchdog-supervised one-second application scheduler;
- timer-triggered ADC acquisition with DMA and a separate ADC interrupt;
- interrupt-free double-buffer USART2 RX DMA;
- hardware-CRC UART commands and responses;
- DAC direct output and timer/DMA waveform generation;
- retained fault and reset diagnostics;
- journaled persistent configuration;
- GPIO, SPI2, and I2C1 APIs; and
- trial boot, anti-rollback, and automatic firmware rollback.

See [architecture](docs/architecture.md) and
[UART protocol](docs/uart_protocol.md) before changing peripheral assignments,
DMA streams, the Flash layout, or host communication.

## Execution overview

```mermaid
flowchart TD
    A["MCU reset"] --> B["Bootloader at 0x08000000"]
    B --> C["Read boot metadata"]
    C --> D{"Valid active application?"}
    D -- "No" --> E["UART firmware-update loop"]
    E --> F["Receive image into staging"]
    F --> G["Validate CRC and vector table"]
    G --> H["Backup active image and install trial"]
    H --> A
    D -- "Yes" --> I["Jump to application at 0x08020000"]
    I --> J["Application Reset_Handler"]
    J --> K["main initializes complete system"]
    K --> L["Start IWDG, DMA engines, and TIM2"]
    L --> M["CPU waits using WFI"]
    M --> N["TIM2 update and ADC trigger"]
    N --> O["Refresh watchdog first"]
    O --> P["Reload TIM2 to one second"]
    P --> Q["Run Timer_Service"]
    Q --> R["Run lower-priority ADC service"]
    R --> M
```

There is no normal program termination. The system repeats the timer/ADC cycle
until a controlled reset, watchdog reset, fault reset, or firmware update.

## 1. Reset and bootloader

Every power-on, watchdog reset, fault reset, or software reset begins in Flash
at `0x08000000`.

The bootloader enters through `startup_stm32.c`, then
`bootloader/bootloader_main.c` initializes the system clock, hardware CRC, and
polling USART2 transport. `bootloader/bootloader.c` loads the boot metadata and
checks:

1. The active image size is valid.
2. The initial stack pointer points into SRAM.
3. The reset handler points into the active application slot.
4. The image hardware CRC matches its metadata.
5. Trial boot attempts remain, if this is a new image.
6. An interrupted installation does not require rollback recovery.

If the active application is valid, the bootloader disables interrupts, moves
`VTOR` to `0x08020000`, loads the application stack pointer, enables interrupts,
and branches to the application reset handler.

If no valid image can be recovered, the bootloader stays in UART update mode.

## 2. Application reset and initialization

The active application is linked at `0x08020000`. Its `Reset_Handler`:

1. Points `VTOR` at the application vector table.
2. Copies initialized data from Flash into SRAM.
3. Clears `.bss`.
4. Preserves the retained `.noinit` fault record.
5. Calls `main()`.

All application hardware initialization is intentionally centralized in
`main.c`. The initialization order is:

1. Capture the RCC reset reason and retained fault state.
2. Enable MemManage, BusFault, UsageFault, unaligned-access, and divide-by-zero
   traps.
3. Configure the 168 MHz system clock.
4. Enable the STM32 hardware CRC unit.
5. Load boot metadata and persistent configuration.
6. Configure TIM2 with an initial 500 ms period and update TRGO.
7. Configure ADC1 channel 0 and DMA2 Stream 0.
8. Configure DAC channel 2 and its TIM6/DMA waveform engine.
9. Configure PC13 as the recovery input and PD12/PD13 as outputs.
10. Configure USART2 and DMA1 Stream 5 double-buffer RX.
11. Configure SPI2 and I2C1 polling/DMA resources.
12. Initialize the UART protocol and application service state.
13. Enable only TIM2 and ADC interrupts.
14. Start the nominal 1.5-second independent watchdog.
15. Start ADC DMA, UART DMA, and TIM2.

After initialization, `main()` repeatedly executes `WFI`. Application logic is
not placed in the background loop.

## 3. Deterministic timer cycle

The first TIM2 update occurs after 500 ms. All subsequent updates occur at a
one-second period.

TIM2 update simultaneously raises the TIM2 interrupt and generates the ADC1
hardware trigger. TIM2 has priority 1 and ADC has priority 2, so the timer
handler runs first.

`TIM2_IRQHandler` always performs this sequence:

1. Refresh the independent watchdog as its first operation.
2. Reload TIM2 with the one-second period.
3. Clear the TIM2 update flag.
4. Call `Timer_Service()`.

This makes failure detection intentional: if the scheduler no longer reaches
the timer handler, the watchdog is not refreshed.

## 4. Application work in Timer_Service

All normal application-level work is executed by `Timer_Service()` in
`application_services.c`:

1. Increment the timer execution counter.
2. Confirm a trial firmware after three healthy executions.
3. Snapshot the UART DMA current target and `NDTR`.
4. Consume completed-buffer tails and partial active-buffer data.
5. Detect UART errors, DMA errors, wraps, overruns, and dropped buffers.
6. Recover the UART DMA stream and reset framing when required.
7. Feed received bytes to the framed command parser.
8. Validate packet version, length, and hardware CRC.
9. Execute accepted commands and transmit framed status responses.
10. Update communication and waveform diagnostics.
11. Sample the PC13 recovery switch.

Supported application commands control:

- 12-bit DAC output;
- PD12 and PD13 output states;
- additional ADC sampling;
- runtime diagnostics;
- persistent configuration;
- sine, triangle, and arbitrary DAC waveforms; and
- retained fault-log reporting.

SPI2 and I2C1 are currently exposed as polling and DMA driver APIs. They are not
directly exposed as unrestricted UART commands.

## 5. ADC execution

TIM2 TRGO starts ADC1 channel 0 at every scheduler boundary. DMA2 Stream 0 moves
the 12-bit result into a one-word circular SRAM buffer without generating a DMA
interrupt.

At an ADC clock of 21 MHz and the selected 480-cycle sampling time, one
conversion takes approximately `(480 + 12) / 21 MHz = 23.4 us`. No artificial
0.4-0.5 second conversion delay is used.

After `Timer_Service()` returns, the lower-priority `ADC_IRQHandler`:

1. Checks ADC and DMA overrun state.
2. Confirms DMA completion.
3. Reads the DMA result and clears completion flags.
4. Applies configured offset and Q15 gain calibration.
5. Clamps the calibrated result to 0-4095.
6. Updates the ADC result and conversion counter.
7. Starts one additional conversion if requested over UART.

## 6. Background hardware operation

While the CPU is sleeping or servicing the periodic application:

- USART2 continuously writes received bytes into two alternating 16 KiB SRAM
  buffers through DMA1 Stream 5.
- TIM6 can pace DAC channel 2 samples through DMA1 Stream 6 without a CPU
  interrupt.
- SPI2 polling or DMA transfers use DMA1 Streams 3 and 4.
- I2C1 polling or DMA transfers use DMA1 Streams 0 and 7.
- Only TIM2 and ADC are enabled in the NVIC.

## 7. Watchdog, faults, and controlled recovery

The independent watchdog is configured for a nominal 1.5 seconds using the
configured LSI frequency assumption. It has no interrupt vector on STM32F407;
it resets the MCU directly. The unused WWDG vector is routed to
`Default_Handler`.

HardFault, MemManage, BusFault, UsageFault, NMI, and all unexpected peripheral
interrupts enter the default fault path. Before resetting, `fault_log.c` stores
the following in retained `.noinit` SRAM:

- fault code and active exception number;
- raw stack pointer and exception return value;
- R0-R3, R12, LR, PC, and xPSR;
- CFSR, HFSR, DFSR, MMFAR, BFAR, and AFSR;
- RCC reset flags; and
- a retained fault occurrence counter.

Extended floating-point exception frames are accounted for when locating the
core exception frame. The record survives software and watchdog resets, but it
does not survive complete power loss.

PC13 is sampled once per timer service. A consecutive logical `1-0-1` sequence
records `FAULT_CODE_RECOVERY_SWITCH` and requests a controlled system reset.
The next boot still passes through normal application validation.

## 8. UART firmware update and rollback

The updater in `tools/uart_updater.py` uses the same versioned, framed hardware
CRC protocol as the application.

The update sequence is:

1. `BEGIN` supplies the monotonically increasing version, padded image size,
   and expected image CRC.
2. The bootloader rejects an old or non-increasing version.
3. Sector 6 is erased and sequential `DATA` chunks are written into staging.
4. `FINALIZE` validates the complete image CRC and vector table.
5. The current active application is copied into rollback sector 7.
6. Recovery metadata is committed before active sector 5 is erased.
7. The staging image is copied into the active slot.
8. The new image is marked as a trial with three boot attempts.
9. The MCU resets into the trial image.
10. The application confirms itself after three healthy timer executions.
11. Repeated failure before confirmation restores the rollback image.

CRC protects against accidental corruption. It does not authenticate the
firmware producer. A hostile-update threat model requires a signed manifest and
public-key signature verification.

## Memory layout

| Region | Address | Size | Purpose |
|---|---:|---:|---|
| Bootloader | `0x08000000` | 48 KiB | Flash sectors 0-2 |
| Boot metadata | `0x0800C000` | 16 KiB | Trial/version/rollback journal, sector 3 |
| Configuration | `0x08010000` | 64 KiB | Persistent configuration journal, sector 4 |
| Active application | `0x08020000` | 128 KiB | Executing image, sector 5 |
| Staging image | `0x08040000` | 128 KiB | Incoming update, sector 6 |
| Rollback image | `0x08060000` | 128 KiB | Previous application, sector 7 |
| SRAM | `0x20000000` | 128 KiB | Stack, data, DMA buffers, and retained fault log |

## Peripheral and DMA ownership

| Function | Peripheral/pin | DMA | Interrupt |
|---|---|---|---|
| Scheduler and ADC trigger | TIM2 TRGO | none | TIM2, priority 1 |
| ADC acquisition | ADC1 IN0 / PA0 | DMA2 Stream 0, Channel 0 | ADC, priority 2 |
| UART RX | USART2 RX / PA3 | DMA1 Stream 5, Channel 4, DBM | none |
| UART TX | USART2 TX / PA2 | polling | none |
| DAC waveform | DAC2 / PA5, TIM6 TRGO | DMA1 Stream 6, Channel 7 | none |
| SPI2 | PB13/PB14/PB15 | DMA1 Streams 3/4, Channel 0 | none |
| I2C1 | PB6/PB7 | DMA1 Streams 7/0, Channel 1 | none |
| Recovery switch | PC13 | none | sampled by timer service |
| GPIO outputs | PD12/PD13 | none | none |

## Repository guide

| Files | Responsibility |
|---|---|
| `startup_stm32.c`, `stm32f4xx.ld` | Application startup, vectors, and active-slot linking |
| `bootloader/` | Boot entry, UART updater transport, installation, and rollback |
| `main.c` | Complete application initialization and idle loop |
| `interrupt_handlers.c` | Watchdog-first TIM2 and ADC service routing |
| `application_services.c` | Periodic application logic and UART command dispatch |
| `uart_dma_driver.*`, `uart_protocol.*` | DMA RX consumption, recovery, framing, and CRC validation |
| `adc_driver.*`, `dac_driver.*`, `dac_waveform.*` | Analog acquisition and output engines |
| `system_diagnostics.*`, `fault_log.*` | Runtime counters and retained exception state |
| `persistent_config.*`, `flash_driver.*` | Journaled settings and internal Flash programming |
| `spi2_driver.*`, `i2c1_driver.*`, `gpio_driver.*` | General peripheral APIs |
| `docs/` | Detailed architecture and wire-protocol specifications |
| `tools/uart_updater.py` | Host-side firmware update utility |

## Build

Install Arm GNU Toolchain so `arm-none-eabi-gcc`, `arm-none-eabi-objcopy`, and
GNU Make are on `PATH`, then run:

```powershell
make all
```

Outputs:

- `build/bootloader.bin`, linked at `0x08000000`
- `build/application.bin`, linked at `0x08020000`

Program the bootloader once with SWD. Send later application updates with:

```powershell
python -m pip install pyserial
python tools/uart_updater.py COM7 build/application.bin 1
```

Increment the image version for every accepted update.

## Host verification

The UART protocol and hardware-compatible CRC fallback have a host test:

```powershell
gcc -std=c11 -Wall -Wextra -Werror -I. `
  tests/uart_protocol_test.c uart_protocol.c hardware_crc.c `
  -o tests/uart_protocol_test.exe
./tests/uart_protocol_test.exe
```

The I2C GPIO configuration enables internal pull-ups for a defined idle state,
but real I2C hardware still requires correctly sized external pull-up
resistors. Flash programming uses 32-bit parallelism and assumes the target is
operated in the corresponding STM32F407 voltage range, normally 3.3 V.
