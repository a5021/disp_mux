#ifndef DISP_MUX_H
#define DISP_MUX_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Multiplexed LED display driver.
 *
 * The display is scanned as DISP_MUX_SLOTS time slots of 16 bits each:
 * - low byte:  segment mask (seven-segment control) or 8 data lines;
 * - high byte: digit select or auxiliary control lines.
 *
 * Slots 0..2 are fixed seven-segment digits. Slot 3 is generic: it can be
 * a fourth seven-segment digit, eight discrete LEDs, or other control lines.
 */
#define DISP_MUX_SLOTS  4u
#define DISP_MUX_DIGITS 3u

/* Segment bits for the low byte of a slot. */
#define DISP_SEG_A       (1u << 0)
#define DISP_SEG_B       (1u << 1)
#define DISP_SEG_C       (1u << 2)
#define DISP_SEG_D       (1u << 3)
#define DISP_SEG_E       (1u << 4)
#define DISP_SEG_F       (1u << 5)
#define DISP_SEG_G       (1u << 6)
#define DISP_SEG_DP      (1u << 7)
#define DISP_SEG_ALL     (DISP_SEG_A | DISP_SEG_B | DISP_SEG_C | DISP_SEG_D | \
                          DISP_SEG_E | DISP_SEG_F | DISP_SEG_G | DISP_SEG_DP)

/* Frame buffer read by DMA. It holds the complete display state; there is no
 * shadow select table. The low byte of each slot is at the lower address. */
extern volatile uint16_t disp_frame[DISP_MUX_SLOTS];

/* Load the high-byte select/control bits for each slot into disp_frame and
 * clear all low bytes. slot_select[slot] contains only high-byte bits. */
void disp_init(const uint16_t slot_select[DISP_MUX_SLOTS]);

/* Clear the low byte of every slot, turning segments/data off while
 * preserving the high-byte select/control bits. Use disp_write_slot(slot, 0)
 * to turn a whole slot off. */
void disp_clear(void);

/* Replace the low byte of a slot with a segment/data mask, preserving the
 * current high-byte select/control bits.
 * This is the normal call for digits 0..2 and for a digit-like slot 3. */
void disp_set_digit(uint8_t slot, uint8_t mask);

/* Write/read the full 16-bit value of any slot (raw access). */
void disp_write_slot(uint8_t slot, uint16_t value);
uint16_t disp_read_slot(uint8_t slot);

/* Set or clear individual bits in a slot; other bits are preserved. */
void disp_set_bits(uint8_t slot, uint16_t bits);
void disp_clear_bits(uint8_t slot, uint16_t bits);

#ifdef __cplusplus
}
#endif

#endif /* DISP_MUX_H */
