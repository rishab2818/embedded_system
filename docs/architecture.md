# STM32F407 deterministic firmware architecture

## Execution model

- `main()` owns every initialization call. It loads persistent configuration,
  configures the clock tree and all peripherals, enables only TIM2 and ADC
  interrupts, starts DMA engines, starts the IWDG, and finally starts TIM2.
- TIM2 first expires after 500 ms. Its ISR refreshes the IWDG as its first
  operation, reloads a 1000 ms period, clears the update flag, and calls
  `Timer_Service()`.
- TIM2 update is also ADC1's hardware trigger. ADC1 channel 0 produces one
  12-bit sample into a one-word circular DMA buffer. The lower-priority ADC
  interrupt performs calibration and diagnostic accounting after the timer
  service finishes.
- UART RX, DAC waveform output, SPI DMA, and I2C DMA do not enable interrupts.
  Their completion and error states are consumed by service APIs.
- All unexpected exception and IRQ vectors enter `Default_Handler`, which
  captures the exception frame and Cortex-M fault registers in retained
  `.noinit` RAM and then requests a controlled Cortex-M system reset.

## Peripheral and DMA ownership

| Function | Pin/peripheral | DMA allocation | Interrupt |
|---|---|---|---|
| Scheduler/ADC trigger | TIM2 TRGO | none | TIM2 IRQ, priority 1 |
| ADC sample | ADC1 IN0 / PA0 | DMA2 Stream 0, Channel 0 | ADC IRQ, priority 2 |
| UART RX | USART2 RX / PA3 | DMA1 Stream 5, Channel 4, DBM | none |
| UART TX | USART2 TX / PA2 | polling | none |
| DAC waveform | DAC2 / PA5, TIM6 TRGO | DMA1 Stream 6, Channel 7 | none |
| SPI2 RX/TX | PB14 / PB15, SCK PB13 | DMA1 Streams 3/4, Channel 0 | none |
| I2C1 RX/TX | PB7 / PB6 | DMA1 Streams 0/7, Channel 1 | none |
| Recovery switch | PC13 | none | sampled by `Timer_Service` |
| GPIO outputs | PD12, PD13 | none | none |

TIM6 never generates a CPU interrupt; it exists only to pace DAC DMA. The
independent watchdog has no interrupt vector on STM32F407. WWDG's unused vector
is deliberately routed to `Default_Handler`.

## Flash map (512 KiB part)

| Region | Address | Size | Purpose |
|---|---:|---:|---|
| Bootloader | `0x08000000` | 48 KiB | sectors 0-2 |
| Boot metadata journal | `0x0800C000` | 16 KiB | sector 3 |
| Configuration journal | `0x08010000` | 64 KiB | sector 4 |
| Active application | `0x08020000` | 128 KiB | sector 5 |
| Download staging | `0x08040000` | 128 KiB | sector 6 |
| Rollback image | `0x08060000` | 128 KiB | sector 7 |

Configuration and boot records use append-only records with a CRC and a commit
word written last. An incomplete power-failed record is ignored. Firmware is
downloaded into staging, CRC-checked, the current application is copied to the
rollback sector, and only then is staging copied to the active slot. A trial
image has three boot attempts and confirms itself after three healthy timer
executions. Otherwise the bootloader restores the rollback image.

CRC provides accidental-corruption detection, not authentication. A product
that must resist hostile firmware must add a signed manifest and public-key
verification before accepting an image.

With APB2 at 84 MHz, ADC prescale `/4`, and the selected 480-cycle sample time,
one 12-bit conversion is approximately `(480 + 12) / 21 MHz = 23.4 us`. The
earlier 0.4-0.5 second estimate is therefore not used as a blocking delay.
