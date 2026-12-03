@echo off
rem Flash the DP-666 screen reader firmware (Windows).
rem Usage:  flash-windows.bat [COM port]      e.g. flash-windows.bat COM5
rem Writes only the bootloader, partition table and program: the radio's settings and memories are kept.
setlocal
cd /d "%~dp0"
set ESPTOOL_VERSION=v5.4.0

for %%f in (bootloader.bin partitions.bin firmware.bin) do (
  if not exist "%%f" ( echo Missing %%f - keep this script next to the .bin files. & pause & exit /b 1 )
)

set "ESPTOOL="
where esptool >nul 2>&1 && set "ESPTOOL=esptool"
if not defined ESPTOOL if exist "esptool-bin\esptool.exe" set "ESPTOOL=esptool-bin\esptool.exe"
if not defined ESPTOOL (
  echo Downloading esptool %ESPTOOL_VERSION% from github.com/espressif/esptool ...
  powershell -NoProfile -ExecutionPolicy Bypass -Command ^
    "$ErrorActionPreference='Stop'; [Net.ServicePointManager]::SecurityProtocol='Tls12';" ^
    "Invoke-WebRequest -Uri 'https://github.com/espressif/esptool/releases/download/%ESPTOOL_VERSION%/esptool-%ESPTOOL_VERSION%-windows-amd64.zip' -OutFile 'esptool.zip';" ^
    "Expand-Archive -Force 'esptool.zip' 'esptool-tmp';" ^
    "$d = Get-ChildItem 'esptool-tmp' -Directory | Select-Object -First 1;" ^
    "if (Test-Path 'esptool-bin') { Remove-Item -Recurse -Force 'esptool-bin' };" ^
    "Move-Item $d.FullName 'esptool-bin'; Remove-Item -Recurse -Force 'esptool-tmp','esptool.zip'"
  if errorlevel 1 ( echo Download failed. & pause & exit /b 1 )
  set "ESPTOOL=esptool-bin\esptool.exe"
)

set "TEF_COM=%~1"
:select_port
if not defined TEF_COM set /p "TEF_COM=Podaj numer portu COM lub pelna nazwe, np. 5 albo COM5: "
set "PORT="
for /f "delims=" %%p in ('powershell -NoProfile -Command "$p=([string]$env:TEF_COM).Trim(); if ($p -match '^(?:COM)?([1-9][0-9]*)$') { 'COM'+$matches[1] }"') do set "PORT=%%p"
if not defined PORT (
  echo Nieprawidlowy port. Wpisz np. 5 albo COM5.
  set "TEF_COM="
  goto select_port
)
set "PORT_ARG=--port %PORT%"
echo Wybrano port %PORT%.

echo.
echo 1. Turn the radio off and connect it to this computer with USB.
echo    (If Windows does not see it, install the CH340 USB driver.)
echo 2. Hold the BOOT button and turn the radio on, then let go.
echo 3. Press any key to start flashing...
pause >nul

"%ESPTOOL%" --chip esp32 %PORT_ARG% --baud 115200 --before default-reset --after hard-reset write-flash --flash-mode keep --flash-freq keep --flash-size keep 0x1000 bootloader.bin 0x8000 partitions.bin 0x10000 firmware.bin
if errorlevel 1 ( echo. & echo Flashing failed. Check the cable, the COM port and the BOOT step, then try again. & pause & exit /b 1 )

echo.
echo Done. The radio restarts and starts talking.
pause
