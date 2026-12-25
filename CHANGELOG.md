# Changelog

All notable changes to this project are documented in this file.
Versions follow git tags (`vMAJOR.MINOR.PATCH`).

## [Unreleased]

### Added

- Host unit tests for `disp_mux` core and `make test` target.
- GitHub Actions CI: host tests and STM32F030C8 example cross-build.
- MIT license.
- Keil MDK release `FW_VERSION` definition for both targets.

## [0.1.0] - 2026-12-24

### Added

- Portable `disp_mux` frame buffer and control API.
- STM32F030C8 example with TIM1/DMA/SPI scan and 16-bit constant-current
  LED driver interface.
- Git-derived firmware version in Makefile builds.
