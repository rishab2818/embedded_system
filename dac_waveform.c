#include "dac_waveform.h"

#include "rcc_clock.h"
#include "stm32f4xx_map.h"

#include <stdint.h>

#define DAC_CR_CHANNEL2_MASK       (0x3FFFUL << 16)
#define DAC_CR_EN2                 (1U << 16)
#define DAC_CR_TEN2                (1U << 18)
#define DAC_CR_TSEL2_TIM6_TRGO     (0U << 19)
#define DAC_CR_DMAEN2              (1U << 28)

#define TIM_CR1_CEN                (1U << 0)
#define TIM_CR2_MMS_UPDATE         (2U << 4)
#define TIM_EGR_UG                 (1U << 0)

#define DMA_SXCR_EN                (1U << 0)
#define DMA_SXCR_CIRC              (1U << 8)
#define DMA_SXCR_MINC              (1U << 10)
#define DMA_SXCR_PSIZE_HALFWORD    (1U << 11)
#define DMA_SXCR_MSIZE_HALFWORD    (1U << 13)
#define DMA_SXCR_PL_HIGH           (2U << 16)
#define DMA_SXCR_CHSEL_7           (7U << 25)
#define DMA_STREAM6_ALL_FLAGS      (0x3DU << 16)
#define DMA_STREAM6_ERROR_FLAGS    ((1U << 16) | (1U << 18) | (1U << 19))
#define DMA_DISABLE_TIMEOUT        1000000UL
#define DAC_TIMER_COUNTER_HZ       1000000UL
#define DAC_TIMER_PRESCALER \
    ((APB1_TIMER_FREQ_HZ / DAC_TIMER_COUNTER_HZ) - 1UL)

static const uint16_t sineUnitLut[64U] = {
    2048U,2249U,2447U,2642U,2831U,3013U,3185U,3346U,
    3495U,3630U,3750U,3853U,3939U,4007U,4056U,4085U,
    4095U,4085U,4056U,4007U,3939U,3853U,3750U,3630U,
    3495U,3346U,3185U,3013U,2831U,2642U,2447U,2249U,
    2048U,1846U,1648U,1453U,1264U,1082U,910U,749U,
    600U,465U,345U,242U,156U,88U,39U,10U,
    0U,10U,39U,88U,156U,242U,345U,465U,
    600U,749U,910U,1082U,1264U,1453U,1648U,1846U
};

static uint16_t waveformSamples[DAC_WAVEFORM_MAX_SAMPLES]
    __attribute__((aligned(4)));
static uint16_t waveformSampleCount;
static DAC_WaveformType_t loadedType;

static bool DMA1_Stream6_Disable(void)
{
    uint32_t timeout = DMA_DISABLE_TIMEOUT;
    DMA1_Stream6->CR &= ~DMA_SXCR_EN;
    while ((DMA1_Stream6->CR & DMA_SXCR_EN) != 0U) {
        if (timeout-- == 0U) {
            return false;
        }
    }
    return true;
}

bool DAC_Waveform_SetSampleRate(uint32_t sampleRateHz)
{
    uint32_t timerTicks;

    if ((sampleRateHz == 0U) || (sampleRateHz > DAC_TIMER_COUNTER_HZ)) {
        return false;
    }
    timerTicks = (DAC_TIMER_COUNTER_HZ + (sampleRateHz / 2U)) / sampleRateHz;
    if ((timerTicks == 0U) || (timerTicks > 65536UL)) {
        return false;
    }
    TIM6->ARR = timerTicks - 1U;
    TIM6->CNT = 0U;
    TIM6->EGR = TIM_EGR_UG;
    TIM6->SR = 0U;
    return true;
}

bool DAC_Waveform_Init(uint32_t sampleRateHz)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM6EN | RCC_APB1ENR_DACEN;
    (void)RCC->APB1ENR;

    RCC->APB1RSTR |= RCC_APB1RSTR_TIM6RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_TIM6RST;
    TIM6->CR1 = 0U;
    TIM6->CR2 = TIM_CR2_MMS_UPDATE;
    TIM6->PSC = DAC_TIMER_PRESCALER;

    if (!DMA1_Stream6_Disable()) {
        return false;
    }
    DMA1->HIFCR = DMA_STREAM6_ALL_FLAGS;
    DMA1_Stream6->PAR = (uint32_t)(uintptr_t)&DAC->DHR12R2;
    DMA1_Stream6->M0AR = (uint32_t)(uintptr_t)waveformSamples;
    DMA1_Stream6->M1AR = 0U;
    DMA1_Stream6->NDTR = 1U;
    DMA1_Stream6->FCR = 0U;
    DMA1_Stream6->CR = DMA_SXCR_CHSEL_7 | DMA_SXCR_PL_HIGH
                     | DMA_SXCR_MSIZE_HALFWORD | DMA_SXCR_PSIZE_HALFWORD
                     | DMA_SXCR_MINC | DMA_SXCR_CIRC;
    waveformSamples[0] = 0U;
    waveformSampleCount = 1U;
    loadedType = DAC_WAVEFORM_STOPPED;
    return DAC_Waveform_SetSampleRate(sampleRateHz);
}

static uint16_t Clamp12Bit(int32_t value)
{
    if (value < 0) {
        return 0U;
    }
    if (value > 4095) {
        return 4095U;
    }
    return (uint16_t)value;
}

bool DAC_Waveform_LoadSine(uint16_t amplitude, uint16_t offset,
                           uint16_t sampleCount)
{
    uint16_t index;

    if ((sampleCount < 4U) || (sampleCount > DAC_WAVEFORM_MAX_SAMPLES)
        || (amplitude > 4095U) || (offset > 4095U)) {
        return false;
    }
    for (index = 0U; index < sampleCount; ++index) {
        uint32_t lutIndex = ((uint32_t)index * 64U) / sampleCount;
        int32_t centered = (int32_t)sineUnitLut[lutIndex] - 2048;
        int32_t scaled = (centered * (int32_t)amplitude) / 4095;
        waveformSamples[index] = Clamp12Bit((int32_t)offset + scaled);
    }
    waveformSampleCount = sampleCount;
    loadedType = DAC_WAVEFORM_SINE;
    return true;
}

bool DAC_Waveform_LoadTriangle(uint16_t amplitude, uint16_t offset,
                               uint16_t sampleCount)
{
    uint16_t index;

    if ((sampleCount < 4U) || (sampleCount > DAC_WAVEFORM_MAX_SAMPLES)
        || (amplitude > 4095U) || (offset > 4095U)) {
        return false;
    }
    for (index = 0U; index < sampleCount; ++index) {
        uint32_t phase = ((uint32_t)index * 4096U) / sampleCount;
        int32_t triangle = (phase < 2048U)
            ? (int32_t)(phase * 2U) - 2048
            : 6143 - (int32_t)(phase * 2U);
        waveformSamples[index] = Clamp12Bit(
            (int32_t)offset + (triangle * (int32_t)amplitude) / 4095);
    }
    waveformSampleCount = sampleCount;
    loadedType = DAC_WAVEFORM_TRIANGLE;
    return true;
}

bool DAC_Waveform_LoadArbitrary(uint16_t sampleOffset,
                                const uint16_t *samples,
                                uint16_t sampleCount,
                                bool finalChunk)
{
    uint16_t index;

    if ((samples == NULL) || (sampleCount == 0U)
        || ((uint32_t)sampleOffset + sampleCount
            > DAC_WAVEFORM_MAX_SAMPLES)) {
        return false;
    }
    for (index = 0U; index < sampleCount; ++index) {
        waveformSamples[sampleOffset + index] = Clamp12Bit(samples[index]);
    }
    if (finalChunk) {
        waveformSampleCount = sampleOffset + sampleCount;
        loadedType = DAC_WAVEFORM_ARBITRARY;
    }
    return true;
}

bool DAC_Waveform_Start(DAC_WaveformType_t type)
{
    if ((type == DAC_WAVEFORM_STOPPED) || (type != loadedType)
        || (waveformSampleCount == 0U) || !DMA1_Stream6_Disable()) {
        return false;
    }
    TIM6->CR1 &= ~TIM_CR1_CEN;
    DMA1->HIFCR = DMA_STREAM6_ALL_FLAGS;
    DMA1_Stream6->M0AR = (uint32_t)(uintptr_t)waveformSamples;
    DMA1_Stream6->NDTR = waveformSampleCount;
    DMA1_Stream6->CR |= DMA_SXCR_EN;
    DAC->CR = (DAC->CR & ~DAC_CR_CHANNEL2_MASK)
            | DAC_CR_EN2 | DAC_CR_TEN2 | DAC_CR_TSEL2_TIM6_TRGO
            | DAC_CR_DMAEN2;
    TIM6->CNT = 0U;
    TIM6->CR1 |= TIM_CR1_CEN;
    return true;
}

void DAC_Waveform_Stop(void)
{
    TIM6->CR1 &= ~TIM_CR1_CEN;
    (void)DMA1_Stream6_Disable();
    DAC->CR &= ~(DAC_CR_TEN2 | DAC_CR_DMAEN2);
}

bool DAC_Waveform_IsHealthy(void)
{
    return (DMA1->HISR & DMA_STREAM6_ERROR_FLAGS) == 0U;
}

uint16_t DAC_Waveform_GetSampleCount(void)
{
    return waveformSampleCount;
}
