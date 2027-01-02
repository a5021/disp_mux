#include <stdint.h>
#include <stdio.h>

#include "check.h"
#include "stm32f0xx.h"

RCC_TypeDef mock_rcc;
GPIO_TypeDef mock_gpio;
SPI_TypeDef mock_spi;
DMA_Channel_TypeDef mock_dma;
TIM_TypeDef mock_tim;

#include "../examples/stm32f030c8/src/board_display.c"

static unsigned xfer_calls;
static uint16_t last_tx;
static uint16_t loop_rx = 0xFFFFu;
static uint16_t loop_xor;

static uint16_t loopback_xfer(uint16_t value) {
  uint16_t rx = (uint16_t)(loop_rx ^ loop_xor);
  loop_rx = value;
  last_tx = value;
  xfer_calls++;
  return rx;
}

static void test_selftest_passes(void) {
  loop_rx = 0xFFFFu;
  loop_xor = 0u;
  xfer_calls = 0;
  last_tx = 0xFFFFu;

  CHECK(display_selftest_run(loopback_xfer) == 0);
  CHECK(xfer_calls == 4u);
  CHECK(last_tx == 0x0000u);
}

static void test_selftest_detects_mismatch(void) {
  loop_rx = 0xFFFFu;
  loop_xor = 0x0001u;
  xfer_calls = 0;

  CHECK(display_selftest_run(loopback_xfer) == -1);
  CHECK(xfer_calls == 4u);
}

static void test_init_failure_leaves_scan_stopped(void) {
  mock_rcc = (RCC_TypeDef){0};
  mock_gpio = (GPIO_TypeDef){0};
  mock_spi = (SPI_TypeDef){0};
  mock_dma = (DMA_Channel_TypeDef){0};
  mock_tim = (TIM_TypeDef){0};

  /* Mock DR always returns the word just written, which fails the loopback. */
  mock_spi.SR = SPI_SR_TXE | SPI_SR_RXNE;

  CHECK(board_display_init() == -1);
  CHECK(mock_dma.CCR == 0u);
  CHECK(mock_dma.CNDTR == 0u);
  CHECK(mock_tim.ARR == 0u);
  CHECK(mock_tim.BDTR == 0u);
  CHECK(mock_tim.CR1 == 0u);
  CHECK((mock_gpio.BSRR & (1u << 11u)) != 0u);          /* OE# high */
  CHECK((mock_gpio.BSRR & (1u << (8u + 16u))) != 0u);   /* LE low */
}

int main(void) {
  test_selftest_passes();
  test_selftest_detects_mismatch();
  test_init_failure_leaves_scan_stopped();

  puts("board display tests passed");
  return 0;
}
