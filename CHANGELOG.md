# Changelog

All notable changes to this project are documented in this file.
Versions follow git tags (`vMAJOR.MINOR.PATCH`).

## [Unreleased]

### Added

- Host unit tests for `disp_mux` core and `make test` target.
- GitHub Actions CI: host tests and STM32F030C8 example cross-build.
- MIT license.
- Power-on loopback self-test of the LED driver shift register in the
  STM32F030C8 example (SDO via PA6); `board_display_init()` returns `-1` on
  failure.
- Host tests for the example board port and self-test using mocked STM32
  registers (`tests/test_board_display.c`).
- Medium GPIO speed (`OSPEEDR = 01`) for SPI and display control pins in the
  STM32F030C8 example.
- Keil MDK pre-build script (`gen_fw_version.cmd`) generating the firmware
  version header from git, matching the Makefile; local Keil startup, system
  and CMSIS headers replace the RTE components.

### Changed

- `disp_frame[]` is now the single source of display state: `disp_init()`
  loads the high byte, `disp_clear()` preserves select bits, and
  `disp_set_digit()` preserves the current high byte.
- STM32F030C8 example documentation aligned with the board: STP16DP05 driver,
  PA6/SDO connection, internal pulls and `R-EXT` current.

### Fixed

- GCC bare-metal link warnings and RWX LOAD segment in the STM32F030C8 example
  (`-nostartfiles`, `_init` hook).
- Latch zero into the LED driver outputs before enabling TIM1 scanning in the
  STM32F030C8 example, preventing an undefined power-on latch state.
- Makefile debug builds use a separate `build-debug/` directory and matching
  flags; host unit tests and `make test` target cover both core and board code.

## [0.1.0] - 2026-12-24

### Added

- Portable `disp_mux` frame buffer and control API.
- STM32F030C8 example with TIM1/DMA/SPI scan and 16-bit constant-current
  LED driver interface.
- Git-derived firmware version in Makefile builds.
