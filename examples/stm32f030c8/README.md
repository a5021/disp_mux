# disp_mux example

Minimal buildable example for the portable `disp_mux` library (`../..`).
It demonstrates how to connect the library frame buffer to STM32F030 scan
hardware without carrying the full panel application.

The display interface is a **16-bit constant-current LED sink driver**:
MBI5026, TB62726, STP16CP05, STP16DP05 or TLC5926 (or an equivalent part). These
chips combine a 16-bit serial shift register, latch, output enable and 16
constant-current sink outputs; LED current is set by one external resistor on
the `R-EXT`/`REXT` pin, not by resistors in every segment line. Logic `1` in a
frame bit turns the corresponding sink output ON (pulls the load to GND).
The STP16DP05 is pin-compatible with the STP16CP05 and adds an output
error-detection mode; the scan sequence here does not enter that mode.

The example shows the static picture `12` on digits 0 and 1 and drives the
generic slot 3 as eight LEDs plus auxiliary control bits. The scan itself is
done continuously by TIM1, DMA1 channel 5 and SPI1.

## Files

- `inc/board_display.h` — board-specific slot 3 control bits and port API.
- `src/board_display.c` — hardware port: clock enables, display GPIO pins,
  SPI1, DMA channel 5 and TIM1 configuration, plus binding `disp_frame`.
- `src/main.c` — minimal `main()` and `disp_*` usage example.
- `inc/stm32f030x8.h`, `inc/stm32f0xx.h`, `inc/CMSIS/`, `inc/system_stm32f0xx.h`
  — device headers.
- `src/startup_stm32f030x8.s`, `src/system_stm32f0xx.c` — GCC startup and clock setup.
- `MDK-ARM/startup_stm32f030x8.s` — Keil (ARM syntax) startup for the same device.
- `gen_fw_version.cmd` — Keil pre-build script generating `inc/fw_version.h` from git.
- `Makefile`, `MDK-ARM/Project.uvprojx`, linker script, J-Flash project.

## Build

```sh
make
```

Produces `build/project.elf`, `build/project.hex`, `build/project.bin` using
`arm-none-eabi-gcc` (`-Wall -Werror -Wextra -Wpedantic -O3 -flto -DNDEBUG`).
`make debug` builds a debug variant in `build-debug/` with separate object files
(`-O0 -g3 -gdwarf-4 -DDEBUG -DUSE_SWD=1`); `make clean` removes `build/` and
`build-debug/`.

Keil MDK target `MDK-ARM/Project.uvprojx` uses the same sources and options
(ARM Compiler 6, `-O3 -flto -DNDEBUG` for Release, `-O0 -gdwarf-4 -DDEBUG
-DUSE_SWD=1` for Debug, `-Wall -Werror -Wextra -Wpedantic`
plus `-Wno-invalid-utf8` for the legacy ST headers) and builds
`Objects/Project.axf` and `Objects/Project.hex`. It uses local startup, system
and CMSIS headers, so no RTE components are required; the device pack
`Keil.STM32F0xx_DFP` must be installed. The Keil pre-build command runs
`gen_fw_version.cmd` and passes the same `git describe` version as the Makefile.

## MCU connections

The driver's pins have different names in different datasheets; the functional
mapping used by this example is:

| MCU pin | STM32 function | LED driver pin | Function |
|---|---|---|---|
| PA5 | SPI1_SCK (AF0) | SCLK / CLK | shift clock |
| PA7 | SPI1_MOSI (AF0) | SDI / SIN | serial data input |
| PA8 | TIM1_CH1 (AF2) | LATCH / LE / LAT | latch strobe |
| PA11 | TIM1_CH4 (AF2) | OE# / BLANK | output enable (active low) |
| PA6 | SPI1_MISO (AF0) | SDO | driver serial data out (self-test) |

SPI1 is a 16-bit master, mode 0, MSB first, 4 MHz (PCLK/2 at 8 MHz HSI). PA5,
PA7, PA8 and PA11 use medium GPIO speed (`OSPEEDR = 01`, up to 10 MHz). The
16 bits of one slot word go to the driver's 16-bit shift register, then
LATCH transfers them to the output latch. `OE#` is held high during reset
(STP16DP05 has an internal 300 kΩ pull-up; add an external pull-up for drivers
without one) so outputs stay off until firmware takes control; the STP16DP05
LE input has an internal 200 kΩ pull-down. During scanning PA11 generates a
short high blanking pulse around each latch edge. During initialization PA11
is driven high as a GPIO before the pin is switched to TIM1, and PA8 pulses
once to latch zero before scanning starts.

## Driver outputs

Each frame word is a 16-bit halfword shifted MSB-first; for the usual driver
input order (the last bit shifted in reaches OUT0):

| Raw frame bits | Driver outputs | Load |
|---|---|---|
| bit 0..7 (low byte) | OUT0..OUT7 | segments A, B, C, D, E, F, G, DP sinks |
| bit 8 (`0x0100`) | OUT8 | auxiliary LED / `AUX_LED_WAIT` sink |
| bit 9 (`0x0200`) | OUT9 | digit 0 select switch sink (`TUBE_1`) |
| bit 10 (`0x0400`) | OUT10 | digit 1 select switch sink (`TUBE_2`) |
| bit 11 (`0x0800`) | OUT11 | digit 2 select switch sink (`TUBE_3`) |
| bit 12 (`0x1000`) | OUT12 | slot 3 select / LED bank switch sink (`TUBE_4`) |
| bit 13..15 (`0x2000..0x8000`) | OUT13..OUT15 | free/raw control lines |

Check the exact shift order and package pinout for the chosen part
(MBI5026/TB62726/STP16CP05/STP16DP05/TLC5926). These are 16-channel
constant-current sinks with serial input, clock, latch and output enable; pin
numbers, latch edge and output numbering vary, so follow the specific
datasheet.

### Seven-segment digits

For common-anode seven-segment displays:

- OUT0..OUT7 are shared segment cathode sinks (A..G, DP); each segment of all
  digits connects to the corresponding OUT pin.
- Each digit's common anode is supplied from the LED rail through a high-side
  PNP/P-channel MOSFET switch. Its control node is pulled low through the
  corresponding driver output (OUT9, OUT10, OUT11; OUT12 for a fourth digit)
  and held off by a pull-up resistor when that output is not sinking.
- During slot 0 only OUT9 is active, so digit 0 receives its segment pattern;
  during slot 1 only OUT10 is active; etc. One slot lasts 2.5 ms and the
  4-slot frame lasts 10 ms (100 Hz).

For common-cathode displays or parts with different output polarity, add the
required inverting high-side/low-side driver stage; the frame bits themselves
remain active-high ones for the sink outputs.

### Slot 3 variants

- **Fourth seven-segment digit:** wire its common anode like the other digits
  with OUT12 as select and share OUT0..OUT7 segment cathodes. Use
  `disp_set_digit(3, mask)` with `slot_select[3] = 0x1000`.
- **Eight discrete LEDs:** connect each LED anode to the LED supply through
  the shared OUT0..OUT7 segment sinks; the bank's common return/supply is
  enabled by OUT12 only in slot 3. The separate auxiliary LED can be connected
  from the positive rail to OUT8 (bit 8 = `0x0100`), which is active only in
  slot 3 because other slots have this bit low.
- **Other contacts:** OUT8, OUT13..OUT15 are high-byte bits that are zero in
  slots 0..2 and controllable in slot 3. OUT0..OUT7 carry segment data in every
  slot, so arbitrary loads on them need external gating/latching. All slot 3
  signals are time-qualified for 2.5 ms out of 10 ms; they are not static DC
  outputs.

## Power-on self-test

Before TIM1 is configured, `board_display_init()` drives PA8 (`LE`) low and
PA11 (`OE#`) high as GPIO outputs, then runs a loopback over the driver's shift
register:

- shifts out the unknown power-on contents with `0x0000`;
- shifts `0xA55A`, `0x5AA5`, `0x0000` and reads SDO through `PA6`;
- each received word must equal the previous transmitted word (16-bit shift
  register latency);
- pulses `LE` high then low while `OE#` is high, latching zero into the output
  latch before TIM1 outputs are enabled;
- returns `0` on success, `-1` on mismatch. On failure `main()` does not start
  the scan, so the display stays blank.

This checks the MCU SPI, SDO wiring and the 16-bit shift register, and prevents
an undefined power-on latch state from reaching the LEDs. It does not test LED
outputs, driver outputs or MOSFET switches; the STP16DP05 output error-detection
mode is not used by this example.

## How the connection works in software

`board_display_init()` runs with the scan stopped:

1. Enables GPIOA, DMA1, SPI1 and TIM1 clocks (HSI 8 MHz default).
2. Calls `disp_init(slot_select)` with slot selects
   `0x0200`, `0x0400`, `0x0800`, `0x1000`.
3. Configures PA5/PA7 as SPI1 SCK/MOSI (PA6 as MISO), PA8/PA11 as GPIO
   outputs with `LE` low and `OE#` high (medium GPIO speed), SPI1 as a 16-bit
   master at 4 MHz, and runs the shift-register self-test through SDO/PA6. It
   returns early on failure with `OE#` left high.
4. Pulses `LE` to latch zero into the driver outputs, switches PA8/PA11 to
   TIM1 CH1/CH4, and configures DMA1 channel 5 circular (4 halfwords from
   `disp_frame` to `SPI1->DR`) and TIM1 center-aligned PWM:
   - `ARR = 9999`: 2.5 ms period;
   - `RCR = 1`: update/DMA every 2.5 ms;
   - `CCR1 = 1` (`LATCH`), `CCR4 = 180` (`OUT_E` blanking).
5. `board_display_start()` sets `TIM1->CR1 = CEN | CMS0` and the hardware
   refreshes the four slots continuously.

The application changes `disp_frame` only through the `disp_*` API; the CPU
never scans slots. Four 2.5 ms slots make a 10 ms frame (100 Hz).

## Power and reset notes

- Power the LED driver from the logic supply required by the chosen part
  (check VIH against 3.3 V STM32 outputs if using a 5 V part); put 100 nF
  decoupling at the driver.
- Fit the current-setting resistor on `R-EXT`/`REXT` according to the driver
  datasheet (for STP16DP05, 1 kΩ sets about 20 mA per output). Do not fit
  per-segment ballast resistors unless required by the display module.
- `OE#` should be held high while MCU pins are high-impedance and LATCH low.
  STP16DP05 has an internal 300 kΩ pull-up on OE# (pin 21) and 200 kΩ
  pull-down on LE (pin 4), so external resistors are optional for it. For
  other driver parts, add an external pull-up on OE# and pull-down on LATCH;
  add pull-downs on SCLK/SDI if the driver input structure requires them.
- Digit common switches carry the sum of all active segment currents; use
  transistors/MOSFETS sized for that current, not the driver output directly.

## Porting

The hardware-specific part is isolated in `board_display.c`. For another board
or MCU, replace that file and call `disp_init()` plus bind your scan source
to `disp_frame`. The core library in `../..` stays unchanged.

See `../../README.md` for the frame format and API reference.

## Versioning

The example Makefile derives `FW_VERSION` from the library repository:

```sh
git describe --tags --dirty --always
```

and passes it to the compiler as `-DFW_VERSION="..."`. The Keil project runs
`gen_fw_version.cmd ..\inc\fw_version.h` as a pre-build step, generating the
ignored header `inc/fw_version.h` with the same `git describe` string; `src/main.c`
includes that header when `FW_VERSION` is not defined by the compiler.
Both toolchains therefore report the same version. The string is kept in the
binary as `fw_version[]`; if git is unavailable it falls back to `"unknown"`.
Open `README.md` at the repository root for tests and CI.

- Clean build at tag `v0.1.0`: `v0.1.0`
- Modified tracked files: `v0.1.0-dirty`
- Commits after the tag: `v0.1.0-1-g<short-hash>`
- Explicit override: `make FW_VERSION=test-1`

`main.o` is rebuilt on every `make` invocation to pick up a changed git
description; other objects stay cached. Every build also prints the version
to the terminal:

```text
Firmware version: v0.1.0
```
