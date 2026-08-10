#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#define APP_TIMER_INITIAL_PERIOD_MS 500U
#define APP_TIMER_PERIOD_MS         1000U
#define APP_WATCHDOG_TIMEOUT_MS     1500U
#define APP_IWDG_LSI_FREQUENCY_HZ   32000U

#define APP_UART_BAUD_RATE           115200UL
#define APP_UART_FRAME_BITS          10UL
#define APP_UART_RX_BUFFER_SIZE      16384UL
#define APP_DAC_SAMPLE_RATE_HZ       10000UL
#define APP_SPI2_BIT_RATE_HZ         1000000UL
#define APP_I2C1_BUS_RATE_HZ         100000UL

#define APP_TIM2_IRQ_PRIORITY       1U
#define APP_ADC_IRQ_PRIORITY        2U

_Static_assert(APP_TIMER_INITIAL_PERIOD_MS < APP_WATCHDOG_TIMEOUT_MS,
               "Initial timer period must be shorter than watchdog timeout");
_Static_assert(APP_TIMER_PERIOD_MS < APP_WATCHDOG_TIMEOUT_MS,
               "Recurring timer period must be shorter than watchdog timeout");
_Static_assert(APP_IWDG_LSI_FREQUENCY_HZ > 0U,
               "IWDG LSI frequency must be provided");
_Static_assert(APP_UART_RX_BUFFER_SIZE > 0UL,
               "UART DMA buffer must not be empty");
_Static_assert(APP_UART_RX_BUFFER_SIZE <= 65535UL,
               "DMA transfer count must fit NDTR");
_Static_assert((APP_UART_RX_BUFFER_SIZE &
                (APP_UART_RX_BUFFER_SIZE - 1UL)) == 0UL,
               "UART DMA buffer size must be a power of two");
_Static_assert(APP_UART_RX_BUFFER_SIZE >
               (((APP_UART_BAUD_RATE * APP_TIMER_PERIOD_MS)
                 + (APP_UART_FRAME_BITS * 1000UL) - 1UL) /
                (APP_UART_FRAME_BITS * 1000UL)),
               "UART DMA buffer must cover more than one timer period");

#endif /* APP_CONFIG_H */
