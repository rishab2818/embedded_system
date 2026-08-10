#ifndef STM32F4XX_MAP_H
#define STM32F4XX_MAP_H

#include <stddef.h>
#include <stdint.h>

#define FLASH_R_BASE (0x40023C00UL) /*!< FLASH registers base address */
#define RCC_R_BASE   (0x40023800UL) /*!< RCC registers base address */
#define DMA1_BASE    (0x40026000UL) /*!< DMA1 controller base address */
#define DMA2_BASE    (0x40026400UL) /*!< DMA2 controller base address */
#define DMA1_STREAM0_BASE (DMA1_BASE + 0x0010UL)
#define DMA1_STREAM3_BASE (DMA1_BASE + 0x0058UL)
#define DMA1_STREAM4_BASE (DMA1_BASE + 0x0070UL)
#define DMA1_STREAM5_BASE (DMA1_BASE + 0x0088UL)
#define DMA1_STREAM6_BASE (DMA1_BASE + 0x00A0UL)
#define DMA1_STREAM7_BASE (DMA1_BASE + 0x00B8UL)
#define DMA2_STREAM0_BASE (DMA2_BASE + 0x0010UL)
#define GPIOA_BASE   (0x40020000UL) /*!< GPIO port A base address */
#define GPIOB_BASE   (0x40020400UL) /*!< GPIO port B base address */
#define GPIOC_BASE   (0x40020800UL) /*!< GPIO port C base address */
#define GPIOD_BASE   (0x40020C00UL) /*!< GPIO port D base address */
#define ADC1_BASE    (0x40012000UL) /*!< ADC1 registers base address */
#define ADC_COMMON_BASE (ADC1_BASE + 0x0300UL)
#define CRC_BASE     (0x40023000UL) /*!< Hardware CRC unit base address */
#define DAC_BASE     (0x40007400UL) /*!< DAC registers base address */
#define USART2_BASE  (0x40004400UL) /*!< USART2 registers base address */
#define SPI2_BASE    (0x40003800UL) /*!< SPI2 registers base address */
#define I2C1_BASE    (0x40005400UL) /*!< I2C1 registers base address */
#define IWDG_BASE    (0x40003000UL) /*!< Independent watchdog base address */
#define TIM2_BASE    (0x40000000UL) /*!< TIM2 registers base address */
#define TIM6_BASE    (0x40001000UL) /*!< TIM6 registers base address */
#define SCS_BASE          (0xE000E000UL)              /* System Control Space Base */
#define NVIC_BASE         (SCS_BASE + 0x0100UL)       /* NVIC Base */
#define SCB_BASE          (SCS_BASE + 0x0D00UL)       /* System Control Block Base */


typedef  struct{
    volatile uint32_t ACR;
    volatile uint32_t KEYR;
    volatile uint32_t OPTKEYR;
    volatile uint32_t SR;
    volatile uint32_t CR;
    volatile uint32_t OPTCR;
}FLASH_TypeDef;

typedef struct {
    volatile uint32_t CR;       /* 0x00: Clock Control Register */
    volatile uint32_t PLLCFGR;  /* 0x04: PLL Configuration Register */
    volatile uint32_t CFGR;     /* 0x08: Clock Configuration Register */
    volatile uint32_t CIR;      /* 0x0C: Clock Interrupt Register */
    volatile uint32_t AHB1RSTR; /* 0x10: AHB1 Peripheral Reset Register */
    volatile uint32_t AHB2RSTR; /* 0x14: AHB2 Peripheral Reset Register */
    volatile uint32_t AHB3RSTR; /* 0x18: AHB3 Peripheral Reset Register */
    uint32_t RESERVED0;         /* 0x1C */
    volatile uint32_t APB1RSTR; /* 0x20: APB1 Peripheral Reset Register */
    volatile uint32_t APB2RSTR; /* 0x24: APB2 Peripheral Reset Register */
    uint32_t RESERVED1[2];      /* 0x28 - 0x2C */
    volatile uint32_t AHB1ENR;  /* 0x30: AHB1 Peripheral Clock Enable Register */
    volatile uint32_t AHB2ENR;  /* 0x34: AHB2 Peripheral Clock Enable Register */
    volatile uint32_t AHB3ENR;  /* 0x38: AHB3 Peripheral Clock Enable Register */
    uint32_t RESERVED2;         /* 0x3C */
    volatile uint32_t APB1ENR;  /* 0x40: APB1 Peripheral Clock Enable Register */
    volatile uint32_t APB2ENR;  /* 0x44: APB2 Peripheral Clock Enable Register */
    uint32_t RESERVED3[2U];     /* 0x48 - 0x4C */
    volatile uint32_t AHB1LPENR;/* 0x50: AHB1 low-power clock enable */
    volatile uint32_t AHB2LPENR;/* 0x54: AHB2 low-power clock enable */
    volatile uint32_t AHB3LPENR;/* 0x58: AHB3 low-power clock enable */
    uint32_t RESERVED4;         /* 0x5C */
    volatile uint32_t APB1LPENR;/* 0x60: APB1 low-power clock enable */
    volatile uint32_t APB2LPENR;/* 0x64: APB2 low-power clock enable */
    uint32_t RESERVED5[2U];     /* 0x68 - 0x6C */
    volatile uint32_t BDCR;     /* 0x70: Backup domain control register */
    volatile uint32_t CSR;      /* 0x74: Clock control/status register */
} RCC_TypeDef;

typedef struct {
    volatile uint32_t MODER;    /* 0x00: GPIO port mode register */
    volatile uint32_t OTYPER;   /* 0x04: GPIO port output type register */
    volatile uint32_t OSPEEDR;  /* 0x08: GPIO port output speed register */
    volatile uint32_t PUPDR;    /* 0x0C: GPIO port pull-up/pull-down register */
    volatile uint32_t IDR;      /* 0x10: GPIO port input data register */
    volatile uint32_t ODR;      /* 0x14: GPIO port output data register */
    volatile uint32_t BSRR;     /* 0x18: GPIO port bit set/reset register */
    volatile uint32_t LCKR;     /* 0x1C: GPIO port configuration lock register */
    volatile uint32_t AFR[2U];  /* 0x20-0x24: alternate function registers */
} GPIO_TypeDef;

typedef struct {
    volatile uint32_t LISR;     /* 0x00: Low interrupt status register */
    volatile uint32_t HISR;     /* 0x04: High interrupt status register */
    volatile uint32_t LIFCR;    /* 0x08: Low interrupt flag clear register */
    volatile uint32_t HIFCR;    /* 0x0C: High interrupt flag clear register */
} DMA_TypeDef;

typedef struct {
    volatile uint32_t CR;       /* 0x00: Stream configuration register */
    volatile uint32_t NDTR;     /* 0x04: Number of data items register */
    volatile uint32_t PAR;      /* 0x08: Peripheral address register */
    volatile uint32_t M0AR;     /* 0x0C: Memory 0 address register */
    volatile uint32_t M1AR;     /* 0x10: Memory 1 address register */
    volatile uint32_t FCR;      /* 0x14: FIFO control register */
} DMA_Stream_TypeDef;

typedef struct {
    volatile uint32_t CR1;      /* 0x00: Control register 1 */
    volatile uint32_t CR2;      /* 0x04: Control register 2 */
    volatile uint32_t SMCR;     /* 0x08: Slave mode control register */
    volatile uint32_t DIER;     /* 0x0C: DMA/interrupt enable register */
    volatile uint32_t SR;       /* 0x10: Status register */
    volatile uint32_t EGR;      /* 0x14: Event generation register */
    volatile uint32_t CCMR1;    /* 0x18: Capture/compare mode register 1 */
    volatile uint32_t CCMR2;    /* 0x1C: Capture/compare mode register 2 */
    volatile uint32_t CCER;     /* 0x20: Capture/compare enable register */
    volatile uint32_t CNT;      /* 0x24: Counter */
    volatile uint32_t PSC;      /* 0x28: Prescaler */
    volatile uint32_t ARR;      /* 0x2C: Auto-reload register */
} TIM_TypeDef;

typedef struct {
    volatile uint32_t KR;       /* 0x00: Key register */
    volatile uint32_t PR;       /* 0x04: Prescaler register */
    volatile uint32_t RLR;      /* 0x08: Reload register */
    volatile uint32_t SR;       /* 0x0C: Status register */
} IWDG_TypeDef;

typedef struct {
    volatile uint32_t SR;       /* 0x00: Status register */
    volatile uint32_t CR1;      /* 0x04: Control register 1 */
    volatile uint32_t CR2;      /* 0x08: Control register 2 */
    volatile uint32_t SMPR1;    /* 0x0C: Sample time register 1 */
    volatile uint32_t SMPR2;    /* 0x10: Sample time register 2 */
    volatile uint32_t JOFR[4U]; /* 0x14-0x20: Injected channel offsets */
    volatile uint32_t HTR;      /* 0x24: Watchdog high threshold */
    volatile uint32_t LTR;      /* 0x28: Watchdog low threshold */
    volatile uint32_t SQR1;     /* 0x2C: Regular sequence register 1 */
    volatile uint32_t SQR2;     /* 0x30: Regular sequence register 2 */
    volatile uint32_t SQR3;     /* 0x34: Regular sequence register 3 */
    volatile uint32_t JSQR;     /* 0x38: Injected sequence register */
    volatile uint32_t JDR[4U];  /* 0x3C-0x48: Injected data registers */
    volatile uint32_t DR;       /* 0x4C: Regular data register */
} ADC_TypeDef;

typedef struct {
    volatile uint32_t CSR;      /* 0x00: Common status register */
    volatile uint32_t CCR;      /* 0x04: Common control register */
    volatile uint32_t CDR;      /* 0x08: Common regular data register */
} ADC_Common_TypeDef;

typedef struct {
    volatile uint32_t DR;       /* 0x00: CRC data register */
    volatile uint8_t IDR;       /* 0x04: Independent data register */
    uint8_t RESERVED0[3U];
    volatile uint32_t CR;       /* 0x08: Control register */
} CRC_TypeDef;

typedef struct {
    volatile uint32_t SR;       /* 0x00: Status register */
    volatile uint32_t DR;       /* 0x04: Data register */
    volatile uint32_t BRR;      /* 0x08: Baud rate register */
    volatile uint32_t CR1;      /* 0x0C: Control register 1 */
    volatile uint32_t CR2;      /* 0x10: Control register 2 */
    volatile uint32_t CR3;      /* 0x14: Control register 3 */
    volatile uint32_t GTPR;     /* 0x18: Guard time/prescaler register */
} USART_TypeDef;

typedef struct {
    volatile uint32_t CR;       /* 0x00: Control register */
    volatile uint32_t SWTRIGR;  /* 0x04: Software trigger register */
    volatile uint32_t DHR12R1;  /* 0x08: Channel 1 12-bit right-aligned data */
    volatile uint32_t DHR12L1;  /* 0x0C: Channel 1 12-bit left-aligned data */
    volatile uint32_t DHR8R1;   /* 0x10: Channel 1 8-bit data */
    volatile uint32_t DHR12R2;  /* 0x14: Channel 2 12-bit right-aligned data */
    volatile uint32_t DHR12L2;  /* 0x18: Channel 2 12-bit left-aligned data */
    volatile uint32_t DHR8R2;   /* 0x1C: Channel 2 8-bit data */
    volatile uint32_t DHR12RD;  /* 0x20: Dual 12-bit right-aligned data */
    volatile uint32_t DHR12LD;  /* 0x24: Dual 12-bit left-aligned data */
    volatile uint32_t DHR8RD;   /* 0x28: Dual 8-bit data */
    volatile uint32_t DOR1;     /* 0x2C: Channel 1 output data register */
    volatile uint32_t DOR2;     /* 0x30: Channel 2 output data register */
    volatile uint32_t SR;       /* 0x34: Status register */
} DAC_TypeDef;

typedef struct {
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t CRCPR;
    volatile uint32_t RXCRCR;
    volatile uint32_t TXCRCR;
    volatile uint32_t I2SCFGR;
    volatile uint32_t I2SPR;
} SPI_TypeDef;

typedef struct {
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t OAR1;
    volatile uint32_t OAR2;
    volatile uint32_t DR;
    volatile uint32_t SR1;
    volatile uint32_t SR2;
    volatile uint32_t CCR;
    volatile uint32_t TRISE;
    volatile uint32_t FLTR;
} I2C_TypeDef;

typedef struct {
    volatile uint32_t ISER[8U];       /* 0x000: Interrupt Set Enable Registers */
    uint32_t RESERVED0[24U];
    volatile uint32_t ICER[8U];       /* 0x080: Interrupt Clear Enable Registers */
    uint32_t RSERVED1[24U];
    volatile uint32_t ISPR[8U];       /* 0x100: Interrupt Set Pending Registers */
    uint32_t RESERVED2[24U];
    volatile uint32_t ICPR[8U];       /* 0x180: Interrupt Clear Pending Registers */
    uint32_t RESERVED3[24U];
    volatile uint32_t IABR[8U];       /* 0x200: Interrupt Active Bit Registers */
    uint32_t RESERVED4[56U];
    volatile uint8_t  IPR[240U];      /* 0x300: Interrupt Priority Registers (Byte-accessible) */
} NVIC_TypeDef;

typedef struct {
    volatile uint32_t CPUID;          /* 0x00: CPUID Base Register */
    volatile uint32_t ICSR;           /* 0x04: Interrupt Control and State Register */
    volatile uint32_t VTOR;           /* 0x08: Vector Table Offset Register */
    volatile uint32_t AIRCR;          /* 0x0C: Application Interrupt and Reset Control Register */
    volatile uint32_t SCR;            /* 0x10: System Control Register */
    volatile uint32_t CCR;            /* 0x14: Configuration and Control Register */
    volatile uint8_t  SHPR[12U];      /* 0x18: System Handlers Priority Registers */
    volatile uint32_t SHCSR;          /* 0x24: System Handler Control and State Register */
    volatile uint32_t CFSR;           /* 0x28: Configurable fault status register */
    volatile uint32_t HFSR;           /* 0x2C: HardFault status register */
    volatile uint32_t DFSR;           /* 0x30: Debug fault status register */
    volatile uint32_t MMFAR;          /* 0x34: MemManage fault address register */
    volatile uint32_t BFAR;           /* 0x38: BusFault address register */
    volatile uint32_t AFSR;           /* 0x3C: Auxiliary fault status register */
} SCB_TypeDef;

_Static_assert(offsetof(RCC_TypeDef, APB2ENR) == 0x44U,
               "RCC register layout mismatch");
_Static_assert(offsetof(FLASH_TypeDef, CR) == 0x10U,
               "FLASH register layout mismatch");
_Static_assert(offsetof(RCC_TypeDef, CSR) == 0x74U,
               "RCC CSR register layout mismatch");
_Static_assert(offsetof(GPIO_TypeDef, PUPDR) == 0x0CU,
               "GPIO register layout mismatch");
_Static_assert(offsetof(DMA_Stream_TypeDef, FCR) == 0x14U,
               "DMA stream register layout mismatch");
_Static_assert(offsetof(TIM_TypeDef, ARR) == 0x2CU,
               "TIM2 register layout mismatch");
_Static_assert(offsetof(IWDG_TypeDef, SR) == 0x0CU,
               "IWDG register layout mismatch");
_Static_assert(offsetof(ADC_TypeDef, DR) == 0x4CU,
               "ADC register layout mismatch");
_Static_assert(offsetof(ADC_Common_TypeDef, CCR) == 0x04U,
               "ADC common register layout mismatch");
_Static_assert(offsetof(CRC_TypeDef, CR) == 0x08U,
               "CRC register layout mismatch");
_Static_assert(offsetof(USART_TypeDef, CR3) == 0x14U,
               "USART register layout mismatch");
_Static_assert(offsetof(DAC_TypeDef, DOR1) == 0x2CU,
               "DAC register layout mismatch");
_Static_assert(offsetof(SPI_TypeDef, DR) == 0x0CU,
               "SPI register layout mismatch");
_Static_assert(offsetof(I2C_TypeDef, FLTR) == 0x24U,
               "I2C register layout mismatch");
_Static_assert(offsetof(NVIC_TypeDef, IPR) == 0x300U,
               "NVIC register layout mismatch");
_Static_assert(offsetof(SCB_TypeDef, SHCSR) == 0x24U,
               "SCB register layout mismatch");
_Static_assert(offsetof(SCB_TypeDef, AFSR) == 0x3CU,
               "SCB fault register layout mismatch");

#define FLASH ((FLASH_TypeDef *)FLASH_R_BASE)
#define RCC ((RCC_TypeDef *)RCC_R_BASE)
#define DMA1 ((DMA_TypeDef *)DMA1_BASE)
#define DMA2 ((DMA_TypeDef *)DMA2_BASE)
#define DMA1_Stream0 ((DMA_Stream_TypeDef *)DMA1_STREAM0_BASE)
#define DMA1_Stream3 ((DMA_Stream_TypeDef *)DMA1_STREAM3_BASE)
#define DMA1_Stream4 ((DMA_Stream_TypeDef *)DMA1_STREAM4_BASE)
#define DMA1_Stream5 ((DMA_Stream_TypeDef *)DMA1_STREAM5_BASE)
#define DMA1_Stream6 ((DMA_Stream_TypeDef *)DMA1_STREAM6_BASE)
#define DMA1_Stream7 ((DMA_Stream_TypeDef *)DMA1_STREAM7_BASE)
#define DMA2_Stream0 ((DMA_Stream_TypeDef *)DMA2_STREAM0_BASE)
#define GPIOA ((GPIO_TypeDef *)GPIOA_BASE)
#define GPIOB ((GPIO_TypeDef *)GPIOB_BASE)
#define GPIOC ((GPIO_TypeDef *)GPIOC_BASE)
#define GPIOD ((GPIO_TypeDef *)GPIOD_BASE)
#define ADC1 ((ADC_TypeDef *)ADC1_BASE)
#define ADC_COMMON ((ADC_Common_TypeDef *)ADC_COMMON_BASE)
#define CRC ((CRC_TypeDef *)CRC_BASE)
#define DAC ((DAC_TypeDef *)DAC_BASE)
#define USART2 ((USART_TypeDef *)USART2_BASE)
#define SPI2 ((SPI_TypeDef *)SPI2_BASE)
#define I2C1 ((I2C_TypeDef *)I2C1_BASE)
#define IWDG ((IWDG_TypeDef *)IWDG_BASE)
#define TIM2 ((TIM_TypeDef *)TIM2_BASE)
#define TIM6 ((TIM_TypeDef *)TIM6_BASE)
#define NVIC  ((NVIC_TypeDef *)  NVIC_BASE)
#define SCB   ((SCB_TypeDef *)   SCB_BASE)

/* Peripheral reset and clock enable bits. */
#define RCC_AHB1ENR_GPIOAEN (1U << 0)
#define RCC_AHB1ENR_GPIOBEN (1U << 1)
#define RCC_AHB1ENR_GPIOCEN (1U << 2)
#define RCC_AHB1ENR_GPIODEN (1U << 3)
#define RCC_AHB1RSTR_DMA1RST (1U << 21)
#define RCC_AHB1RSTR_DMA2RST (1U << 22)
#define RCC_AHB1ENR_DMA1EN   (1U << 21)
#define RCC_AHB1ENR_DMA2EN   (1U << 22)
#define RCC_AHB1ENR_CRCEN    (1U << 12)
#define RCC_APB1RSTR_TIM2RST (1U << 0)
#define RCC_APB1RSTR_TIM6RST (1U << 4)
#define RCC_APB1RSTR_SPI2RST (1U << 14)
#define RCC_APB1RSTR_I2C1RST (1U << 21)
#define RCC_APB1RSTR_USART2RST (1U << 17)
#define RCC_APB1RSTR_DACRST  (1U << 29)
#define RCC_APB2RSTR_ADCRST  (1U << 8)
#define RCC_APB1ENR_TIM2EN   (1U << 0)
#define RCC_APB1ENR_TIM6EN   (1U << 4)
#define RCC_APB1ENR_SPI2EN   (1U << 14)
#define RCC_APB1ENR_USART2EN (1U << 17)
#define RCC_APB1ENR_I2C1EN   (1U << 21)
#define RCC_APB1ENR_DACEN    (1U << 29)
#define RCC_APB2ENR_ADC1EN   (1U << 8)

/* Reset flags in RCC_CSR. */
#define RCC_CSR_RMVF         (1U << 24)
#define RCC_CSR_BORRSTF      (1U << 25)
#define RCC_CSR_PINRSTF      (1U << 26)
#define RCC_CSR_PORRSTF      (1U << 27)
#define RCC_CSR_SFTRSTF      (1U << 28)
#define RCC_CSR_IWDGRSTF     (1U << 29)
#define RCC_CSR_WWDGRSTF     (1U << 30)
#define RCC_CSR_LPWRRSTF     (1UL << 31)

/* SCB AIRCR Key and Mask definitions */
#define SCB_AIRCR_VECTKEY_MAGIC (0x05FA0000UL)
#define SCB_AIRCR_PRIGROUP_3    (0x00000300UL) /* 4 bits preemption, 0 bits subpriority */


#define FLASH_ACR_LATENCY_5WS (5U << 0)   /* 5 Wait States (150 - 168 MHz range) */
#define FLASH_ACR_PRFTEN      (1U << 8)   /* Prefetch Buffer Enable */
#define FLASH_ACR_ICEN        (1U << 9)   /* Instruction Cache Enable */
#define FLASH_ACR_DCEN        (1U << 10)  /* Data Cache Enable */

#define RCC_CR_HSEON          (1U << 16)  /* High-Speed External Clock Enable */
#define RCC_CR_HSERDY         (1U << 17)  /* High-Speed External Clock Ready Flag */
#define RCC_CR_PLLON          (1U << 24)  /* Main PLL Enable */
#define RCC_CR_PLLRDY         (1U << 25)  /* Main PLL Ready Flag */

#define RCC_PLLCFGR_PLLSRC_HSE (1U << 22)

#define RCC_CFGR_HPRE_DIV1    (0x0U << 4) /* AHB Prescaler = 1 (168 MHz HCLK) */
#define RCC_CFGR_PPRE1_DIV4   (0x5U << 10)/* APB1 Prescaler = 4 (42 MHz PCLK1) */
#define RCC_CFGR_PPRE2_DIV2   (0x4U << 13)/* APB2 Prescaler = 2 (84 MHz PCLK2) */
#define RCC_CFGR_SW_PLL       (0x2U << 0) /* PLL selected as system clock source */
#define RCC_CFGR_SWS_PLL      (0x2U << 2) /* PLL used as system clock source status */


#endif /* STM32F4XX_MAP_H */
