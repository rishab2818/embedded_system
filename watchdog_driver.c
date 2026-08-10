#include "watchdog_driver.h"

#include "stm32f4xx_map.h"

#define IWDG_MAX_RELOAD_TICKS     4096UL
#define IWDG_REGISTER_TIMEOUT     16000000UL

#define IWDG_KR_ENABLE_WRITE      0x5555U
#define IWDG_KR_REFRESH           0xAAAAU
#define IWDG_KR_START             0xCCCCU
#define IWDG_SR_UPDATE_BUSY_MASK  0x3U

static const uint16_t iwdgPrescalerDivisors[] = {
    4U, 8U, 16U, 32U, 64U, 128U, 256U
};

static bool IWDG_WaitForRegisterUpdate(void)
{
    uint32_t timeout = IWDG_REGISTER_TIMEOUT;

    while ((IWDG->SR & IWDG_SR_UPDATE_BUSY_MASK) != 0U) {
        if (timeout == 0U) {
            return false;
        }
        --timeout;
    }

    return true;
}

bool IWDG_InitAndStart(uint32_t timeoutMs, uint32_t lsiFrequencyHz)
{
    uint32_t prescalerCode;
    uint32_t reloadTicks = 0U;
    uint32_t timeoutClockCycles;

    if ((timeoutMs == 0U) ||
        (lsiFrequencyHz == 0U) ||
        (timeoutMs > (UINT32_MAX / lsiFrequencyHz))) {
        return false;
    }

    timeoutClockCycles = timeoutMs * lsiFrequencyHz;

    for (prescalerCode = 0U;
         prescalerCode < (sizeof(iwdgPrescalerDivisors) /
                          sizeof(iwdgPrescalerDivisors[0]));
         ++prescalerCode) {
        uint32_t divisor = iwdgPrescalerDivisors[prescalerCode];
        uint32_t tickDivisor = divisor * 1000U;
        uint32_t calculatedTicks;

        calculatedTicks = timeoutClockCycles / tickDivisor;
        if ((timeoutClockCycles % tickDivisor) != 0U) {
            ++calculatedTicks;
        }
        if (calculatedTicks <= IWDG_MAX_RELOAD_TICKS) {
            reloadTicks = calculatedTicks;
            break;
        }
    }

    if ((prescalerCode >= (sizeof(iwdgPrescalerDivisors) /
                           sizeof(iwdgPrescalerDivisors[0]))) ||
        (reloadTicks == 0U)) {
        return false;
    }

    /* Starting IWDG forces the LSI clock on; it cannot be stopped afterward. */
    IWDG->KR = IWDG_KR_START;
    IWDG->KR = IWDG_KR_ENABLE_WRITE;
    IWDG->PR = prescalerCode;
    IWDG->RLR = reloadTicks - 1U;

    if (!IWDG_WaitForRegisterUpdate()) {
        return false;
    }

    IWDG_Refresh();
    return true;
}

void IWDG_Refresh(void)
{
    IWDG->KR = IWDG_KR_REFRESH;
}
