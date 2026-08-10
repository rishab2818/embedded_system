#ifndef RCC_CLOCK_H
#define RCC_CLOCK_H

#include <stdint.h>
#include <stdbool.h>

#define CPU_FREQ_HZ 168000000UL
#define APB1_FREQ_HZ (CPU_FREQ_HZ / 4)
#define APB2_FREQ_HZ (CPU_FREQ_HZ / 2)
#define APB1_TIMER_FREQ_HZ (APB1_FREQ_HZ * 2U)

bool rcc_clock_init(void);

#endif /* RCC_CLOCK_H */
