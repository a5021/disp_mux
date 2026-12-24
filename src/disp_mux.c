#include "disp_mux.h"

/* Four 16-bit halfwords scanned by DMA; modified only by the functions below. */
volatile uint16_t disp_frame[DISP_MUX_SLOTS];

/* High-byte select/control bits configured for each slot. */
static uint16_t slot_select[DISP_MUX_SLOTS];

/* Copy the board's slot select table and start with a blank frame. */
void disp_init(const uint16_t select[DISP_MUX_SLOTS]) {
  for (unsigned i = 0; i < DISP_MUX_SLOTS; i++) {
    slot_select[i] = select[i];
  }
  disp_clear();
}

/* Turn all slots off. */
void disp_clear(void) {
  for (unsigned i = 0; i < DISP_MUX_SLOTS; i++) {
    disp_frame[i] = 0;
  }
}

/* Write the low byte (segments or LED data) and restore the slot's select bits. */
void disp_set_digit(uint8_t slot, uint8_t mask) {
  if ((unsigned)slot >= DISP_MUX_SLOTS) return;
  disp_frame[slot] = (uint16_t)(slot_select[slot] | (uint16_t)mask);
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
