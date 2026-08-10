#ifndef DAC_WAVEFORM_H
#define DAC_WAVEFORM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DAC_WAVEFORM_MAX_SAMPLES 256U

typedef enum {
    DAC_WAVEFORM_STOPPED = 0U,
    DAC_WAVEFORM_SINE,
    DAC_WAVEFORM_TRIANGLE,
    DAC_WAVEFORM_ARBITRARY
} DAC_WaveformType_t;

bool DAC_Waveform_Init(uint32_t sampleRateHz);
bool DAC_Waveform_SetSampleRate(uint32_t sampleRateHz);
bool DAC_Waveform_LoadSine(uint16_t amplitude, uint16_t offset,
                           uint16_t sampleCount);
bool DAC_Waveform_LoadTriangle(uint16_t amplitude, uint16_t offset,
                               uint16_t sampleCount);
bool DAC_Waveform_LoadArbitrary(uint16_t sampleOffset,
                                const uint16_t *samples,
                                uint16_t sampleCount,
                                bool finalChunk);
bool DAC_Waveform_Start(DAC_WaveformType_t type);
void DAC_Waveform_Stop(void);
bool DAC_Waveform_IsHealthy(void);
uint16_t DAC_Waveform_GetSampleCount(void);

#endif /* DAC_WAVEFORM_H */
