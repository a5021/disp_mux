#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "disp_mux.h"

static const uint16_t test_select[DISP_MUX_SLOTS] = {
  0x0200u, 0x0400u, 0x0800u, 0x1000u
};

static void test_constants(void) {
  assert(DISP_MUX_SLOTS == 4u);
  assert(DISP_MUX_DIGITS == 3u);
  assert(DISP_SEG_A == 0x01u);
  assert(DISP_SEG_DP == 0x80u);
  assert(DISP_SEG_ALL == 0xFFu);
}

static void test_init_and_clear(void) {
  for (unsigned i = 0; i < DISP_MUX_SLOTS; i++) {
    disp_frame[i] = 0xAAAAu;
  }

  disp_init(test_select);
  for (unsigned i = 0; i < DISP_MUX_SLOTS; i++) {
    assert(disp_frame[i] == 0u);
  }

  disp_frame[0] = 0x1234u;
  disp_frame[1] = 0x5678u;
  disp_frame[2] = 0x9ABCu;
  disp_frame[3] = 0xDEF0u;
  disp_clear();
  for (unsigned i = 0; i < DISP_MUX_SLOTS; i++) {
    assert(disp_frame[i] == 0u);
  }
}

static void test_set_digit(void) {
  disp_clear();

  disp_set_digit(0u, (uint8_t)(DISP_SEG_A | DISP_SEG_B));
  assert(disp_frame[0] == (uint16_t)(0x0200u | 0x0003u));

  disp_set_digit(1u, (uint8_t)DISP_SEG_ALL);
  assert(disp_frame[1] == (uint16_t)(0x0400u | 0x00FFu));

  disp_set_digit(2u, 0u);
  assert(disp_frame[2] == 0x0800u);

  /* Slot 3 is generic: select bits come from slot_select[3]. */
  disp_set_digit(3u, (uint8_t)(DISP_SEG_G | DISP_SEG_DP));
  assert(disp_frame[3] == (uint16_t)(0x1000u | 0x0080u | 0x0040u));
}

static void test_raw_access(void) {
  disp_write_slot(2u, 0x1234u);
  assert(disp_read_slot(2u) == 0x1234u);
  assert(disp_frame[2] == 0x1234u);

  disp_set_bits(2u, 0x8001u);
  assert(disp_frame[2] == 0x9235u);

  disp_clear_bits(2u, 0x0001u);
  assert(disp_frame[2] == 0x9234u);

  /* RMW helpers preserve unrelated bits and select bits. */
  disp_set_digit(1u, (uint8_t)DISP_SEG_C);
  assert(disp_frame[1] == (uint16_t)(0x0400u | 0x0004u));
  disp_set_bits(1u, 0x0100u);
  assert(disp_frame[1] == (uint16_t)(0x0504u));
  disp_clear_bits(1u, 0x0400u);
  assert(disp_frame[1] == 0x0104u);
}

static void test_out_of_range(void) {
  disp_clear();

  disp_set_digit((uint8_t)DISP_MUX_SLOTS, 0xFFu);
  disp_write_slot((uint8_t)DISP_MUX_SLOTS, 0xFFFFu);
  disp_set_bits((uint8_t)DISP_MUX_SLOTS, 0xFFFFu);
  disp_clear_bits((uint8_t)DISP_MUX_SLOTS, 0xFFFFu);
  assert(disp_read_slot((uint8_t)DISP_MUX_SLOTS) == 0u);

  for (unsigned i = 0; i < DISP_MUX_SLOTS; i++) {
    assert(disp_frame[i] == 0u);
  }
}

int main(void) {
  test_constants();
  test_init_and_clear();
  test_set_digit();
  test_raw_access();
  test_out_of_range();

  puts("disp_mux host tests passed");
  return 0;
}
