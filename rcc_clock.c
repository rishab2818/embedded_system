#include "rcc_clock.h"
#include "stm32f4xx_map.h"

#define CLOCK_STARTUP_TIMEOUT_CYCLES 0x1000000UL
#define RCC_CFGR_HPRE_MASK            (0xFU << 4)
#define RCC_CFGR_PPRE1_MASK           (0x7U << 10)
#define RCC_CFGR_PPRE2_MASK           (0x7U << 13)
#define RCC_CFGR_SW_MASK              (0x3U << 0)
#define RCC_CFGR_SWS_MASK             (0x3U << 2)

#define RCC_PLLCFGR_PLLM              (8U << 0)
#define RCC_PLLCFGR_PLLN              (336U << 6)
#define RCC_PLLCFGR_PLLP_DIV2         (0U << 16)
#define RCC_PLLCFGR_PLLQ              (7U << 24)

static bool WaitForRegisterValue(volatile const uint32_t *reg,
                                 uint32_t mask,
                                 uint32_t expected)
{
    uint32_t timeout = CLOCK_STARTUP_TIMEOUT_CYCLES;

    while ((*reg & mask) != expected) {
        if (timeout == 0U) {
            return false;
        }
        --timeout;
    }

    return true;
}

bool rcc_clock_init(void)
{
    RCC->CR |= RCC_CR_HSEON;
    if (!WaitForRegisterValue(&RCC->CR, RCC_CR_HSERDY, RCC_CR_HSERDY)) {
        return false;
    }

    FLASH->ACR = FLASH_ACR_LATENCY_5WS
               | FLASH_ACR_PRFTEN
               | FLASH_ACR_ICEN
               | FLASH_ACR_DCEN;

    RCC->CFGR = (RCC->CFGR & ~(RCC_CFGR_HPRE_MASK
                              | RCC_CFGR_PPRE1_MASK
                              | RCC_CFGR_PPRE2_MASK))
                | RCC_CFGR_HPRE_DIV1
                | RCC_CFGR_PPRE1_DIV4
                | RCC_CFGR_PPRE2_DIV2;

    /* Configure the main PLL:
     * Source = HSE (8 MHz)
     * PLLM   = 8   -> Input frequency to VCO = 8 MHz / 8 = 1 MHz
     * PLLN   = 336 -> VCO Output = 1 MHz * 336 = 336 MHz
     * PLLP   = 2   -> SYSCLK = 336 MHz / 2 = 168 MHz (bits [17:16] = 00b)
     * PLLQ   = 7   -> USB/SDIO = 336 MHz / 7 = 48 MHz */
    RCC->PLLCFGR = RCC_PLLCFGR_PLLM
                 | RCC_PLLCFGR_PLLN
                 | RCC_PLLCFGR_PLLP_DIV2
                 | RCC_PLLCFGR_PLLQ
                 | RCC_PLLCFGR_PLLSRC_HSE;

    RCC->CR |= RCC_CR_PLLON;
    if (!WaitForRegisterValue(&RCC->CR, RCC_CR_PLLRDY, RCC_CR_PLLRDY)) {
        return false;
    }

    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW_MASK) | RCC_CFGR_SW_PLL;
    if (!WaitForRegisterValue(&RCC->CFGR,
                              RCC_CFGR_SWS_MASK,
                              RCC_CFGR_SWS_PLL)) {
        return false;
    }

    return true;
}
