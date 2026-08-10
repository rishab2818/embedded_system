#include "adc_driver.h"
#include "app_config.h"
#include "application_services.h"
#include "timer_driver.h"
#include "watchdog_driver.h"
#include "system_diagnostics.h"

void TIM2_IRQHandler(void)
{
    if (TIM2_IsUpdateInterruptPending()) {
        /* Watchdog refresh is intentionally the first service operation. */
        IWDG_Refresh();
        (void)TIM2_SetPeriodMs(APP_TIMER_PERIOD_MS);
        TIM2_ClearUpdateInterrupt();
        Timer_Service();
    }
}

void ADC_IRQHandler(void)
{
    if (ADC1_HasOverrun()) {
        ADC1_ClearOverrun();
        SystemDiagnostics_RecordFault(FAULT_CODE_ADC_OVERRUN);
    }
    if (ADC1_IsConversionComplete()) {
        uint16_t conversionResult = ADC1_ReadResult();
        ADC_Service(conversionResult);
    }
}
