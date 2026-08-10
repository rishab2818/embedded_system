#include "adc_driver.h"

#include "gpio_driver.h"
#include "rcc_clock.h"
#include "stm32f4xx_map.h"

#include <stdint.h>

#define ADC_SR_EOC                 (1U << 1)
#define ADC_SR_OVR                 (1U << 5)
#define ADC_CR1_EOCIE              (1U << 5)
#define ADC_CR1_OVRIE              (1U << 26)
#define ADC_CR2_ADON               (1U << 0)
#define ADC_CR2_DDS                (1U << 9)
#define ADC_CR2_EOCS               (1U << 10)
#define ADC_CR2_DMA_MODE_1         (1U << 14)
#define ADC_CR2_EXTSEL_TIM2_TRGO   (6U << 24)
#define ADC_CR2_EXTEN_RISING       (1U << 28)
#define ADC_CR2_SWSTART            (1U << 30)
#define ADC_SMPR2_SMP0_MASK        (0x7U << 0)
#define ADC_SMPR2_SMP0_480_CYCLES  (0x7U << 0)
#define ADC_SQR1_LENGTH_MASK       (0xFU << 20)
#define ADC_SQR3_SQ1_MASK          (0x1FU << 0)
#define ADC_CCR_ADCPRE_MASK        (0x3U << 16)
#define ADC_CCR_ADCPRE_DIV4        (0x1U << 16)

#define DMA_SXCR_EN                (1U << 0)
#define DMA_SXCR_CIRC              (1U << 8)
#define DMA_SXCR_PSIZE_HALFWORD    (1U << 11)
#define DMA_SXCR_MSIZE_HALFWORD    (1U << 13)
#define DMA_SXCR_PL_HIGH           (2U << 16)
#define DMA_STREAM0_ALL_FLAGS      0x3DU
#define DMA_STREAM0_TCIF           (1U << 5)
#define DMA_STREAM0_ERROR_FLAGS    ((1U << 0) | (1U << 2) | (1U << 3))
#define DMA_DISABLE_TIMEOUT        1000000UL

#define ADC_STABILIZATION_US       3UL
#define ADC_STABILIZATION_CYCLES \
    ((CPU_FREQ_HZ / 1000000UL) * ADC_STABILIZATION_US)

static volatile uint16_t adcLatestSample __attribute__((aligned(4)));

static bool ADC1_ConfigureChannel0Pin(void)
{
    const GPIO_PinConfig_t inputPin = {
        .pin = 0U,
        .mode = GPIO_MODE_ANALOG,
        .outputType = GPIO_OUTPUT_PUSH_PULL,
        .speed = GPIO_SPEED_LOW,
        .pull = GPIO_PULL_NONE,
        .alternateFunction = 0U
    };
    return GPIO_ConfigurePin(GPIOA, &inputPin);
}

static bool DMA2_Stream0_Disable(void)
{
    uint32_t timeout = DMA_DISABLE_TIMEOUT;

    DMA2_Stream0->CR &= ~DMA_SXCR_EN;
    while ((DMA2_Stream0->CR & DMA_SXCR_EN) != 0U) {
        if (timeout-- == 0U) {
            return false;
        }
    }
    return true;
}

static bool ADC1_ConfigureDMA(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN;
    (void)RCC->AHB1ENR;

    if (!DMA2_Stream0_Disable()) {
        return false;
    }
    DMA2->LIFCR = DMA_STREAM0_ALL_FLAGS;
    DMA2_Stream0->PAR = (uint32_t)(uintptr_t)&ADC1->DR;
    DMA2_Stream0->M0AR = (uint32_t)(uintptr_t)&adcLatestSample;
    DMA2_Stream0->M1AR = 0U;
    DMA2_Stream0->NDTR = 1U;
    DMA2_Stream0->FCR = 0U;
    /* DMA2 Stream 0 Channel 0, peripheral-to-memory, one halfword circular. */
    DMA2_Stream0->CR = DMA_SXCR_CIRC | DMA_SXCR_PSIZE_HALFWORD
                     | DMA_SXCR_MSIZE_HALFWORD | DMA_SXCR_PL_HIGH;
    return true;
}

static void ADC1_WaitForStabilization(void)
{
    uint32_t cycles;
    for (cycles = 0U; cycles < ADC_STABILIZATION_CYCLES; ++cycles) {
#if defined(__arm__) || defined(__thumb__)
        __asm volatile ("nop");
#endif
    }
}

bool ADC1_InitChannel0(void)
{
    if (!ADC1_ConfigureChannel0Pin()) {
        return false;
    }

    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    (void)RCC->APB2ENR;
    RCC->APB2RSTR |= RCC_APB2RSTR_ADCRST;
    RCC->APB2RSTR &= ~RCC_APB2RSTR_ADCRST;

    if (!ADC1_ConfigureDMA()) {
        return false;
    }

    ADC_COMMON->CCR = (ADC_COMMON->CCR & ~ADC_CCR_ADCPRE_MASK)
                    | ADC_CCR_ADCPRE_DIV4;
    ADC1->CR1 = ADC_CR1_EOCIE | ADC_CR1_OVRIE;
    ADC1->CR2 = ADC_CR2_DDS | ADC_CR2_EOCS | ADC_CR2_DMA_MODE_1
              | ADC_CR2_EXTSEL_TIM2_TRGO | ADC_CR2_EXTEN_RISING;
    ADC1->SMPR2 = (ADC1->SMPR2 & ~ADC_SMPR2_SMP0_MASK)
                | ADC_SMPR2_SMP0_480_CYCLES;
    ADC1->SQR1 &= ~ADC_SQR1_LENGTH_MASK;
    ADC1->SQR2 = 0U;
    ADC1->SQR3 &= ~ADC_SQR3_SQ1_MASK;
    ADC1->SR = 0U;
    adcLatestSample = 0U;

    ADC1->CR2 |= ADC_CR2_ADON;
    ADC1_WaitForStabilization();
    return true;
}

bool ADC1_StartAcquisition(void)
{
    DMA2->LIFCR = DMA_STREAM0_ALL_FLAGS;
    DMA2_Stream0->NDTR = 1U;
    DMA2_Stream0->CR |= DMA_SXCR_EN;
    return (DMA2_Stream0->CR & DMA_SXCR_EN) != 0U;
}

void ADC1_StartConversion(void)
{
    ADC1->CR2 |= ADC_CR2_SWSTART;
}

bool ADC1_IsConversionComplete(void)
{
    return ((ADC1->SR & ADC_SR_EOC) != 0U);
}

uint16_t ADC1_ReadResult(void)
{
    uint32_t timeout = 1000U;

    while ((DMA2->LISR & DMA_STREAM0_TCIF) == 0U) {
        if (timeout-- == 0U) {
            /* Defensive fallback if DMA arbitration failed unexpectedly. */
            return (uint16_t)ADC1->DR;
        }
    }
#if defined(__arm__) || defined(__thumb__)
    __asm volatile ("dmb" ::: "memory");
#endif
    DMA2->LIFCR = DMA_STREAM0_TCIF;
    ADC1->SR = ~ADC_SR_EOC;
    return adcLatestSample;
}

bool ADC1_HasOverrun(void)
{
    return ((ADC1->SR & ADC_SR_OVR) != 0U)
        || ((DMA2->LISR & DMA_STREAM0_ERROR_FLAGS) != 0U);
}

void ADC1_ClearOverrun(void)
{
    ADC1->SR = ~ADC_SR_OVR;
    DMA2->LIFCR = DMA_STREAM0_ERROR_FLAGS;
}
