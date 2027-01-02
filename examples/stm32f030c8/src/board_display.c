#include "board_display.h"
#include "stm32f0xx.h"

/* High-byte slot selects for this board: digits 0..2 and the slot 3 LED bank. */
static const uint16_t slot_select[DISP_MUX_SLOTS] = {
  0x0200u,
  0x0400u,
  0x0800u,
  BOARD_DISPLAY_SLOT_SELECT_3
};

static void display_gpio_init(void) {
  const uint32_t spi_mask = (3u << (5u * 2u)) | (3u << (6u * 2u)) |
                            (3u << (7u * 2u));
  const uint32_t ctrl_mask = (3u << (8u * 2u)) | (3u << (11u * 2u));
  const uint32_t speed_mask = (3u << (5u * 2u)) | (3u << (7u * 2u)) |
                              (3u << (8u * 2u)) | (3u << (11u * 2u));

  /* PA5/PA7 = SPI1 SCK/MOSI (AF0), PA6 = MISO; PA8/PA11 are GPIO for now. */
  GPIOA->BSRR = (1u << 11u) | (1u << (8u + 16u)); /* OE# high, LE low */
  GPIOA->MODER = (GPIOA->MODER & ~(spi_mask | ctrl_mask)) |
                 (2u << (5u * 2u)) | (2u << (6u * 2u)) | (2u << (7u * 2u)) |
                 (1u << (8u * 2u)) | (1u << (11u * 2u));
  /* Medium speed (01) for the 4 MHz SPI clock/data and latch/blank outputs. */
  GPIOA->OSPEEDR = (GPIOA->OSPEEDR & ~speed_mask) |
                   (1u << (5u * 2u)) | (1u << (7u * 2u)) |
                   (1u << (8u * 2u)) | (1u << (11u * 2u));
  GPIOA->AFR[0] &= ~((0xFu << (4u * 5u)) | (0xFu << (4u * 6u)) |
                     (0xFu << (4u * 7u)));
}

static void display_spi_init(void) {
  /* 16-bit frame, master, mode 0, software NSS, fPCLK/2 (4 MHz at 8 MHz HSI). */
  SPI1->CR2 = SPI_CR2_DS;
  SPI1->CR1 = SPI_CR1_MSTR | SPI_CR1_SPE | SPI_CR1_SSI | SPI_CR1_SSM;
}

/* Full-duplex 16-bit SPI transfer for the power-on self-test. */
static uint16_t display_spi_xfer(uint16_t value) {
  while ((SPI1->SR & SPI_SR_TXE) == 0u) {
  }
  SPI1->DR = value;
  while ((SPI1->SR & SPI_SR_RXNE) == 0u) {
  }
  return (uint16_t)SPI1->DR;
}

typedef uint16_t (*display_xfer_fn)(uint16_t);

/* SDO carries the old shift-register contents, so each received word must
 * equal the previous transmitted word. Leaves the register cleared. */
static int display_selftest_run(display_xfer_fn xfer) {
  int ok = 1;

  (void)xfer(0x0000u);
  if (xfer(0xA55Au) != 0x0000u) ok = 0;
  if (xfer(0x5AA5u) != 0xA55Au) ok = 0;
  if (xfer(0x0000u) != 0x5AA5u) ok = 0;
  return ok ? 0 : -1;
}

static int display_selftest(void) {
  return display_selftest_run(display_spi_xfer);
}

/* Latch the cleared shift register into the outputs while OE# is high. */
static void display_latch_zero(void) {
  GPIOA->BSRR = (1u << 8u); /* LE high */
  for (volatile unsigned i = 0u; i < 16u; i++) {
  }
  GPIOA->BSRR = (1u << (8u + 16u)); /* LE low */
}

/* Switch LATCH/OE# from setup GPIOs to TIM1 alternate functions. */
static void display_tim_gpio_init(void) {
  const uint32_t ctrl_mask = (3u << (8u * 2u)) | (3u << (11u * 2u));
  const uint32_t af_mask = (0xFu << 0u) | (0xFu << 12u);

  GPIOA->MODER = (GPIOA->MODER & ~ctrl_mask) |
                 (2u << (8u * 2u)) | (2u << (11u * 2u));
  GPIOA->AFR[1] = (GPIOA->AFR[1] & ~af_mask) | (2u << 0u) | (2u << 12u);
}

static void display_dma_init(void) {
  DMA1_Channel5->CNDTR = DISP_MUX_SLOTS;
  DMA1_Channel5->CPAR = (uint32_t)(uintptr_t)&SPI1->DR;
  DMA1_Channel5->CMAR = (uint32_t)(uintptr_t)&disp_frame[0];
  DMA1_Channel5->CCR = DMA_CCR_EN | DMA_CCR_DIR | DMA_CCR_CIRC |
                       DMA_CCR_MINC | DMA_CCR_PSIZE_0 | DMA_CCR_MSIZE_0;
}

static void display_tim_init(void) {
  /* TIM1, 8 MHz timer clock, center-aligned mode 1:
   * ARR = 9999 -> 2.5 ms period; RCR = 1 -> update/DMA every 2.5 ms;
   * CH1 (LATCH) CCR=1, CH4 (OUT_E blanking) CCR=180. */
  TIM1->ARR = 10000u - 1u;
  TIM1->CCMR1 = TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1M_2;
  TIM1->CCMR2 = TIM_CCMR2_OC4M_1 | TIM_CCMR2_OC4M_2;
  TIM1->CCR1 = 1u;
  TIM1->CCR4 = 180u;
  TIM1->CCER = TIM_CCER_CC1E | TIM_CCER_CC4E;
  TIM1->DIER = TIM_DIER_UDE;
  TIM1->RCR = 1u;
  TIM1->BDTR = TIM_BDTR_MOE;
}

int board_display_init(void) {
  RCC->AHBENR |= RCC_AHBENR_DMAEN | RCC_AHBENR_GPIOAEN;
  RCC->APB2ENR |= RCC_APB2ENR_TIM1EN | RCC_APB2ENR_SPI1EN;

  disp_init(slot_select);
  display_gpio_init();
  display_spi_init();
  if (display_selftest() != 0) return -1;
  display_latch_zero();
  display_tim_gpio_init();
  display_dma_init();
  display_tim_init();
  return 0;
}

void board_display_start(void) {
  TIM1->CR1 = TIM_CR1_CEN | TIM_CR1_CMS_0;
}
