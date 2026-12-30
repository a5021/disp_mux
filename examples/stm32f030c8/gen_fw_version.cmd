@echo off
setlocal
if "%~1"=="" (
  echo usage: gen_fw_version.cmd OUT_HEADER >&2
  exit /b 1
)
set "VER=unknown"
for /f "delims=" %%v in ('git describe --tags --dirty --always 2^>nul') do set "VER=%%v"
> "%~1" (
  echo #ifndef FW_VERSION_H
  echo #define FW_VERSION_H
  echo #define FW_VERSION "%VER%"
  echo #endif
)
