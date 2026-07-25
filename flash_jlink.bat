@echo off
setlocal
set "JLINK_EXE=D:\Keil5\ARM\Segger\JLink.exe"
set "SCRIPT_DIR=%~dp0"
set "JLINK_SCRIPT=%SCRIPT_DIR%flash.jlink"

if not exist "%JLINK_EXE%" (
    echo [ERROR] JLink.exe not found: %JLINK_EXE%
    exit /b 1
)

if not exist "%SCRIPT_DIR%cmake-build-debug\TiSmartCar.elf" (
    echo [ERROR] Firmware not found: %SCRIPT_DIR%cmake-build-debug\TiSmartCar.elf
    echo Please build TiSmartCar.elf first.
    exit /b 1
)

echo ===== J-Link Flash TiSmartCar =====
echo JLink: %JLINK_EXE%
echo Script: %JLINK_SCRIPT%
echo Firmware: %SCRIPT_DIR%cmake-build-debug\TiSmartCar.elf
echo.

"%JLINK_EXE%" -device MSPM0G3507 -if SWD -speed 4000 -CommandFile "%JLINK_SCRIPT%"
set "RESULT=%ERRORLEVEL%"

echo.
if "%RESULT%"=="0" (
    echo ===== J-Link command finished =====
) else (
    echo ===== J-Link command failed, exit code %RESULT% =====
)

exit /b %RESULT%
