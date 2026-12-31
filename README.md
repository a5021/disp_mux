# disp_mux

Small portable C library for driving a **multiplexed LED display**: a display whose elements are not driven simultaneously, but are switched one by one fast enough for the eye to see a steady picture.

The library contains only the portable frame buffer and its control API. It has no MCU, register, timer, DMA or GPIO dependencies. The hardware scanning engine (timer + DMA + 16-bit constant-current LED driver + pins) belongs to the integrating project.

## Principle

A multiplexed display is scanned in cycles. Each cycle is a **frame** divided into **slots**. During one slot, one group of elements is active:

- the low byte of the slot carries the segment pattern (or 8 independent data lines);
- the high byte carries the select/control bits, normally a one-hot digit select.

The hardware repeatedly walks through all slots:

1. timer requests the next slot word;
2. DMA copies that 16-bit word from `disp_frame[]` to the display interface (for example, SPI);
3. an external 16-bit LED driver (shift register, latch and constant-current outputs) presents the word on the display pins;
4. the active slot is lit for its time slice, then the next slot is selected.

With four slots and a 2.5 ms slot period, one full frame takes 10 ms (100 Hz). Each slot is active for only 25% of the frame, but persistence of vision integrates the repeated frames into a continuous image. Refresh must be high enough to avoid visible flicker (typically 100 Hz or more for a complete frame).

The CPU does not scan the display. It only updates `disp_frame[]`; the timer/DMA/SPI chain refreshes the pins continuously.

## Frame format

`disp_frame` is an array of 4 halfwords (16 bits each):

| Bits | Meaning |
|------|---------|
| 0..7 (low byte) | segment mask or 8 data/control lines |
| 8..15 (high byte) | digit select or auxiliary control lines |

Each slot is a single 16-bit halfword. The reference hardware copies the halfword to the SPI data register with a 16-bit DMA transfer and the LED driver shifts it in MSB-first; byte order in memory does not affect that transfer.

### Slots 0..2: seven-segment digits

Slots 0, 1 and 2 are fixed seven-segment digits. A call such as:

```c
disp_set_digit(0, DISP_SEG_A | DISP_SEG_B | DISP_SEG_C);
```

writes the low-byte segment mask and restores the slot's configured select bits. Segment masks are provided as `DISP_SEG_A` ... `DISP_SEG_G`, `DISP_SEG_DP` and `DISP_SEG_ALL`.

### Slot 3: generic auxiliary slot

Slot 3 has no fixed meaning in the library. It can be used as:

- **a fourth seven-segment digit** — `disp_set_digit(3, mask)` with the fourth digit select bit configured in `slot_select[3]`;
- **eight discrete LEDs** — low byte is the LED mask, a control bit in the high byte enables the LED bank, and other high-byte bits can drive extra lines;
- **arbitrary contacts** — `disp_write_slot(3, raw)` and the bit helpers give raw access to all 16 bits.

Example of a board wiring convention (the values are board-specific, not library constants):

| Slot | Low byte | High byte select/control |
|------|----------|--------------------------|
| 0 | digit 0 segments | `0x0200` (select 0) |
| 1 | digit 1 segments | `0x0400` (select 1) |
| 2 | digit 2 segments | `0x0800` (select 2) |
| 3 | fourth digit / 8 LEDs / raw data | `0x1000` (select 3), optional extra lines such as `0x0100` |

## API

```c
#include "disp_mux.h"

void disp_init(const uint16_t slot_select[DISP_MUX_SLOTS]);
void disp_clear(void);

void disp_set_digit(uint8_t slot, uint8_t mask);

void disp_write_slot(uint8_t slot, uint16_t value);
uint16_t disp_read_slot(uint8_t slot);

void disp_set_bits(uint8_t slot, uint16_t bits);
void disp_clear_bits(uint8_t slot, uint16_t bits);
```

- `disp_init()` loads the high-byte select/control bits for all slots into `disp_frame` and clears the low bytes. Call it before starting hardware scanning.
- `disp_clear()` clears the low byte of every slot, turning segments/data off while preserving the high-byte select/control bits. Use `disp_write_slot(slot, 0)` to turn a whole slot off.
- `disp_set_digit()` replaces the low byte of a slot with a segment/data mask, preserving the current high-byte select/control bits.
- `disp_write_slot()` / `disp_read_slot()` read or write a raw 16-bit slot value.
- `disp_set_bits()` / `disp_clear_bits()` modify selected bits in a slot while preserving the rest.

`disp_frame[]` is the single source of display state; there is no separate select table. High-byte bits written by the raw helpers are therefore kept by later `disp_set_digit()` and `disp_clear()` calls.

All slot-indexed calls ignore out-of-range slot numbers.

## Minimal usage

```c
#include "disp_mux.h"

static const uint16_t slot_select[DISP_MUX_SLOTS] = {
  0x0200u,  /* slot 0 select */
  0x0400u,  /* slot 1 select */
  0x0800u,  /* slot 2 select */
  0x1000u   /* slot 3 select / LED bank enable */
};

void display_example(void) {
  disp_init(slot_select);

  /* Show "1" on digit 0, blank on digits 1 and 2. */
  disp_set_digit(0u, (uint8_t)(DISP_SEG_B | DISP_SEG_C));
  disp_set_digit(1u, 0u);
  disp_set_digit(2u, 0u);

  /* Fourth slot as raw control: all 8 LEDs on, bank enabled, extra line on. */
  disp_write_slot(3u, 0x11FFu);

  /* Clear one LED bit only. */
  disp_clear_bits(3u, 0x0001u);
}
```

## Hardware integration

The library only owns `disp_frame[]`. A working display needs a hardware backend:

1. Connect a 16-bit constant-current LED sink driver to the segment/data and select lines. Suitable parts include **MBI5026**, **TB62726**, **STP16CP05**, **STP16DP05** and **TLC5926** (all have a 16-bit serial shift register, latch, output enable and constant-current sink outputs; check pinout and control polarity in the selected datasheet). Bit = 1 turns the corresponding sink output on.
2. Configure a timer to generate a periodic update request.
3. Configure DMA in circular mode to copy 4 halfwords from `disp_frame` to the serial peripheral, one halfword per timer update.
4. Point the DMA memory address register at `disp_frame`.
5. Generate the driver **latch** strobe after the new word has been shifted, and blank the outputs with the output-enable pin around the latch if ghosting must be prevented.

Reference implementation example (STM32F030C8, HSI 8 MHz):

- TIM1 center-aligned PWM, `ARR = 9999`: 2.5 ms period.
- `RCR = 1`: update/DMA request once per 2.5 ms period.
- DMA1 channel 5 circular, 4 × 16-bit transfers from `disp_frame` to SPI1 data register.
- SPI1 16-bit frame, 4 MHz: one word in 4 µs.
- 4 slots × 2.5 ms = 10 ms frame (100 Hz).
- `LATCH` strobe around the start of the period; output-enable blanking pulse around the latch.

Those numbers and peripherals are just the reference board; the core library does not depend on them.

## Concurrency and tearing

Each API call writes a complete 16-bit slot word. A call that updates several slots (for example, three calls to `disp_set_digit()`) is not atomic with respect to the DMA scan: if the scan passes already-read slots and not-yet-read slots, one frame can briefly mix old and new digits. For a single changing digit the result is indistinguishable from old or new; for multi-digit changes a single 10 ms frame may show a mix.

If strictly consistent frames are required, add a shadow buffer in the application and publish it on a frame boundary (for example, in the DMA transfer-complete interrupt after all four slots have been read). The core library deliberately does not add that complexity.

The API is also not safe for concurrent modification from multiple interrupt contexts. Update the frame from one context, or protect calls with a critical section.

## Files

- `inc/disp_mux.h` — public API, segment names, frame declaration.
- `src/disp_mux.c` — portable frame implementation.
- `examples/stm32f030c8/` - minimal buildable STM32F030C8 example with hardware port and TIM1/DMA/SPI setup. Builds with the Makefile (`arm-none-eabi-gcc`) or the Keil MDK project `MDK-ARM/Project.uvprojx` (ARM Compiler 6) from the same C sources (each toolchain uses its own startup assembly); both derive `FW_VERSION` from `git describe --tags --dirty --always`.
- `tests/test_disp_mux.c` — host unit tests for the portable core.
- `tests/test_board_display.c` — host tests for the example board port and power-on self-test (mocked STM32 registers).
- `.github/workflows/ci.yml` — CI: host tests and cross-build of the example.
- `Makefile` — builds the example (`make`), runs host tests (`make test`), cleans (`make clean`).
- `LICENSE` — MIT license.
- `CHANGELOG.md` — release history.

Build outputs `examples/stm32f030c8/build/project.elf` / `.hex` / `.bin` are
ignored by git.

## Testing

```sh
make test       # host tests for disp_mux core and board self-test
make            # cross-build the STM32F030C8 example
make clean
```

CI runs host tests on Ubuntu and cross-builds the example with
`arm-none-eabi-gcc`, checking that the git-derived `FW_VERSION` string is
present in `project.bin`.

## License

MIT — see `LICENSE`.

## Scope and limits

- Fixed frame format: 4 slots × 16 bits.
- Slots 0..2 are intended for seven-segment digits; slot 3 is generic.
- No hardware initialization, timing configuration, or board definitions are included.
- No dynamic memory allocation; all storage is static.
- The board must supply the 16-bit LED sink driver interface (MBI5026/TB62726/STP16CP05/STP16DP05/TLC5926 or equivalent) and periodic DMA/timer refresh.
