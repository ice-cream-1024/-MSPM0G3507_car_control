@echo off

@rem ========== User settings ==========
@rem Important: Do not add a trailing slash to these directories.

set "SDK_DIR=C:\ti\mspm0_sdk_2_10_00_04"
set "SYSCFG_DIR=C:\ti\sysconfig_1.28.0"

@rem ==============================

set "PROJ_DIR=%~1"
set "FILE_NAME=%~2"

if "%PROJ_DIR%"=="" goto :usage
if "%FILE_NAME%"=="" goto :usage

set "SYSCFG_FILE=%PROJ_DIR%\%FILE_NAME%"
set "SDK_JSON=%SDK_DIR%\.metadata\product.json"
set "CLI_BAT=%SYSCFG_DIR%\sysconfig_cli.bat"
set "NW_EXE=%SYSCFG_DIR%\nw\nw.exe"
set "APP_DIR=%SYSCFG_DIR%\app"

if not exist "%SYSCFG_FILE%" (
  echo ERROR: SysConfig file not found: "%SYSCFG_FILE%"
  exit /b 1
)

if not exist "%SDK_JSON%" (
  echo ERROR: SDK product.json not found: "%SDK_JSON%"
  exit /b 1
)

if not exist "%CLI_BAT%" (
  echo ERROR: SysConfig CLI not found: "%CLI_BAT%"
  exit /b 1
)

if exist "%NW_EXE%" if exist "%APP_DIR%" (
  echo ====== Launch SysConfig GUI ======
  "%NW_EXE%" "%APP_DIR%" --compiler keil -s "%SDK_JSON%" "%SYSCFG_FILE%"
) else (
  echo ====== SysConfig GUI not found, skip GUI ======
  echo Expected GUI path: "%NW_EXE%"
  echo Expected app path: "%APP_DIR%"
)

echo ====== Run SysConfig CLI generator ======
"%CLI_BAT%" ^
  -o "%PROJ_DIR%" ^
  -s "%SDK_JSON%" ^
  --compiler keil ^
  "%SYSCFG_FILE%"
goto :eof

:usage
echo Usage: gui_then_cli.bat ^<directory^> ^<filename.syscfg^>
exit /b 1
