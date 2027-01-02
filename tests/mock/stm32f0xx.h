#ifndef MOCK_STM32F0XX_H
#define MOCK_STM32F0XX_H

#include <stdint.h>

typedef struct {
  volatile uint32_t AHBENR;
  volatile uint32_t APB2ENR;
} RCC_TypeDef;

typedef struct {
  volatile uint32_t MODER;
  volatile uint32_t OSPEEDR;
  volatile uint32_t AFR[2];
  volatile uint32_t ODR;
  volatile uint32_t BSRR;
} GPIO_TypeDef;

typedef struct {
  volatile uint32_t CR1;
  volatile uint32_t CR2;
  volatile uint32_t SR;
  volatile uint16_t DR;
} SPI_TypeDef;

typedef struct {
  volatile uint32_t CCR;
  volatile uint32_t CNDTR;
  volatile uint32_t CPAR;
  volatile uint32_t CMAR;
} DMA_Channel_TypeDef;

typedef struct {
  volatile uint32_t CR1;
  volatile uint32_t ARR;
  volatile uint32_t CCMR1;
  volatile uint32_t CCMR2;
  volatile uint32_t CCR1;
  volatile uint32_t CCR4;
  volatile uint32_t CCER;
  volatile uint32_t DIER;
  volatile uint32_t RCR;
  volatile uint32_t BDTR;
} TIM_TypeDef;

extern RCC_TypeDef mock_rcc;
extern GPIO_TypeDef mock_gpio;
extern SPI_TypeDef mock_spi;
extern DMA_Channel_TypeDef mock_dma;
extern TIM_TypeDef mock_tim;

#define RCC (&mock_rcc)
#define GPIOA (&mock_gpio)
#define SPI1 (&mock_spi)
#define DMA1_Channel5 (&mock_dma)
#define TIM1 (&mock_tim)

#define RCC_AHBENR_DMAEN   (1u << 0)
#define RCC_AHBENR_GPIOAEN (1u << 1)
#define RCC_APB2ENR_TIM1EN (1u << 2)
#define RCC_APB2ENR_SPI1EN (1u << 3)

#define SPI_CR1_MSTR (1u << 0)
#define SPI_CR1_SPE  (1u << 1)
#define SPI_CR1_SSI  (1u << 2)
#define SPI_CR1_SSM  (1u << 3)
#define SPI_CR2_DS   (0xFu << 8)
#define SPI_SR_RXNE  (1u << 0)
#define SPI_SR_TXE   (1u << 1)

#define DMA_CCR_EN      (1u << 0)
#define DMA_CCR_DIR     (1u << 1)
#define DMA_CCR_CIRC    (1u << 2)
#define DMA_CCR_MINC    (1u << 3)
#define DMA_CCR_PSIZE_0 (1u << 4)
#define DMA_CCR_MSIZE_0 (1u << 5)

#define TIM_CCMR1_OC1M_1 (1u << 0)
#define TIM_CCMR1_OC1M_2 (1u << 1)
#define TIM_CCMR2_OC4M_1 (1u << 2)
#define TIM_CCMR2_OC4M_2 (1u << 3)
#define TIM_CCER_CC1E    (1u << 0)
#define TIM_CCER_CC4E    (1u << 1)
#define TIM_DIER_UDE     (1u << 0)
#define TIM_BDTR_MOE     (1u << 0)
#define TIM_CR1_CEN      (1u << 0)
#define TIM_CR1_CMS_0    (1u << 1)

#endif /* MOCK_STM32F0XX_H */
