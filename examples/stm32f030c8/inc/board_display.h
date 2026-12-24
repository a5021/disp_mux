#ifndef BOARD_DISPLAY_H
#define BOARD_DISPLAY_H

#include "disp_mux.h"

#ifdef __cplusplus
extern "C" {
#endif

/* RC panel board select/control bits in the high byte of slot 3. */
#define BOARD_DISPLAY_SLOT_SELECT_3 0x1000u
#define BOARD_DISPLAY_AUX_LED_WAIT  0x0100u

/* Configure display hardware and bind DMA channel 5 to disp_frame.
 * The scan timer is not started yet. */
void board_display_init(void);

/* Start TIM1 scanning. Call after board_display_init() and disp_* updates. */
void board_display_start(void);

#ifdef __cplusplus
}
#endif

#endif /* BOARD_DISPLAY_H */
