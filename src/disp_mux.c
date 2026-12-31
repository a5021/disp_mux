#include "disp_mux.h"

/* Four 16-bit halfwords scanned by DMA; the single source of display state. */
volatile uint16_t disp_frame[DISP_MUX_SLOTS];

/* Load each slot's select/control bits and start with blank segments/data. */
void disp_init(const uint16_t select[DISP_MUX_SLOTS]) {
  for (unsigned i = 0; i < DISP_MUX_SLOTS; i++) {
    disp_frame[i] = (uint16_t)(select[i] & 0xFF00u);
  }
}

/* Turn segments/data off; the select/control bits stay in place. */
void disp_clear(void) {
  for (unsigned i = 0; i < DISP_MUX_SLOTS; i++) {
    disp_frame[i] = (uint16_t)(disp_frame[i] & 0xFF00u);
  }
}

/* Replace the low byte (segments or LED data), keeping the current select bits. */
void disp_set_digit(uint8_t slot, uint8_t mask) {
  if ((unsigned)slot >= DISP_MUX_SLOTS) return;
  disp_frame[slot] = (uint16_t)((disp_frame[slot] & 0xFF00u) | (uint16_t)mask);
}

/* Raw 16-bit slot access, used for a fourth digit, LEDs or arbitrary contacts. */
void disp_write_slot(uint8_t slot, uint16_t value) {
  if ((unsigned)slot >= DISP_MUX_SLOTS) return;
  disp_frame[slot] = value;
}

uint16_t disp_read_slot(uint8_t slot) {
  if ((unsigned)slot >= DISP_MUX_SLOTS) return 0;
  return disp_frame[slot];
}

/* Modify one slot without touching its other bits. */
void disp_set_bits(uint8_t slot, uint16_t bits) {
  if ((unsigned)slot >= DISP_MUX_SLOTS) return;
  disp_frame[slot] = (uint16_t)(disp_frame[slot] | bits);
}

void disp_clear_bits(uint8_t slot, uint16_t bits) {
  if ((unsigned)slot >= DISP_MUX_SLOTS) return;
  disp_frame[slot] = (uint16_t)(disp_frame[slot] & (uint16_t)~bits);
}
