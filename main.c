#include "adc_driver.h"
#include "app_config.h"
#include "application_services.h"
#include "board_gpio.h"
#include "boot_metadata.h"
#include "dac_driver.h"
#include "dac_waveform.h"
#include "fault_log.h"
#include "hardware_crc.h"
#include "i2c1_driver.h"
#include "nvic_driver.h"
#include "persistent_config.h"
#include "rcc_clock.h"
#include "spi2_driver.h"
#include "system_diagnostics.h"
#include "system_control.h"
#include "timer_driver.h"
#include "uart_dma_driver.h"
#include "watchdog_driver.h"

static PersistentConfig_t systemConfig;

static void WaitForInterrupt(void)
{
#if defined(__arm__) || defined(__thumb__)
    __asm volatile ("wfi");
#endif
}

static void FailSafe(FaultCode_t faultCode)
{
    FaultLog_RecordRecoveryRequest((uint32_t)faultCode);
    SystemControl_Reset();
}

int main(void)
{
    /* All system and peripheral initialization is intentionally centralized. */
    SystemDiagnostics_Init();
    SystemControl_EnableFaultHandlers();
    if (!rcc_clock_init()) {
        FailSafe(FAULT_CODE_CONFIG);
    }

    HardwareCRC_Init();
    BootMetadata_ApplicationInit();
    (void)PersistentConfig_Load(&systemConfig);

    TIM2_Init();
    if (!TIM2_SetPeriodMs(APP_TIMER_INITIAL_PERIOD_MS)
        || !ADC1_InitChannel0()
        || !DAC2_InitChannel2()
        || !DAC_Waveform_Init(APP_DAC_SAMPLE_RATE_HZ)
        || !BoardGPIO_Init(systemConfig.gpioOutputDefaults)
        || !UART_DMA_RX_Init(systemConfig.uartBaudRate)
        || !SPI2_Init(APP_SPI2_BIT_RATE_HZ)
        || !I2C1_Init(APP_I2C1_BUS_RATE_HZ)) {
        FailSafe(FAULT_CODE_CONFIG);
    }
    DAC2_SetLimits(systemConfig.dacMinimum, systemConfig.dacMaximum);
    ApplicationServices_Init(&systemConfig);

    NVIC_InitPriorityGrouping();
    NVIC_SetPriority(TIM2_IRQn, APP_TIM2_IRQ_PRIORITY);
    NVIC_SetPriority(ADC_IRQn, APP_ADC_IRQ_PRIORITY);
    NVIC_ClearPendingIRQ(TIM2_IRQn);
    NVIC_ClearPendingIRQ(ADC_IRQn);
    NVIC_EnableIRQ(TIM2_IRQn);
    NVIC_EnableIRQ(ADC_IRQn);

    if (!IWDG_InitAndStart(systemConfig.watchdogTimeoutMs,
                           APP_IWDG_LSI_FREQUENCY_HZ)
        || !ADC1_StartAcquisition()
        || !UART_DMA_RX_Start()) {
        FailSafe(FAULT_CODE_CONFIG);
    }

    /* The first update is 0.5 s; the ISR reloads all later periods to 1 s. */
    TIM2_Start();
    while (1) {
        WaitForInterrupt();
    }
}
