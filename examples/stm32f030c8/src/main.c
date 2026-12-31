#include "board_display.h"

#ifndef FW_VERSION
#include "fw_version.h"
#endif

/* Retained in the image for firmware version diagnostics. */
const volatile char fw_version[] = FW_VERSION;

/* No crti.o is linked for the GCC build (-nostartfiles);
 * __libc_init_array calls this hook. */
#if !defined(__ARMCC_VERSION)
void _init(void) {
}
#endif

/* Minimal application-level demonstration of the disp_mux API. */
static void demo_draw(void) {
  /* Digits 0..2 are seven-segment digits: show "1", "2" and blank. */
  disp_set_digit(0u, (uint8_t)(DISP_SEG_B | DISP_SEG_C));
  disp_set_digit(1u, (uint8_t)(DISP_SEG_A | DISP_SEG_B | DISP_SEG_G |
                               DISP_SEG_E | DISP_SEG_D));
  disp_set_digit(2u, 0u);

  /* Slot 3: eight data lines on, bank enabled, extra line on. */
  disp_write_slot(3u, (uint16_t)(BOARD_DISPLAY_SLOT_SELECT_3 |
                                 BOARD_DISPLAY_AUX_LED_WAIT |
                                 0x00FFu));

  /* Clear one LED bit while preserving the rest of slot 3. */
  disp_clear_bits(3u, 0x0001u);
}

int main(void) {
  (void)fw_version[0];
  if (board_display_init() == 0) {
    board_display_start();
    demo_draw();
  }

  for (;;) {
  }
}
