@echo off
setlocal

rem ============================================================
rem  Build + Flash script (OpenOCD + ST-Link)
rem  Usage: double-click this file, or run flash.bat in a terminal
rem ============================================================

set "PROJ=%~dp0MDK-ARM\stm32project_001TestProject.uvprojx"
set "HEX=%~dp0MDK-ARM\stm32project_001TestProject\stm32project_001TestProject.hex"
set "UV4=C:\Keil_v5\UV4\UV4.exe"
set "OCD=%USERPROFILE%\Tools\openocd\bin\openocd.exe"
set "OCD_SCRIPTS=%USERPROFILE%\Tools\openocd\openocd\scripts"

echo.
echo [1/2] Building project...
"%UV4%" -b "%PROJ%" -j0 -o "%~dp0MDK-ARM\build.log"
if errorlevel 1 (
    echo.
    echo BUILD FAILED - see MDK-ARM\build.log
    pause
    exit /b 1
)
echo Build OK.

echo.
echo [2/2] Flashing target...
"%OCD%" -s "%OCD_SCRIPTS%" -f interface/stlink.cfg -f target/stm32f1x.cfg -c "program {%HEX%} verify reset exit"
if errorlevel 1 (
    echo.
    echo FLASH FAILED - check ST-Link connection
    pause
    exit /b 1
)

echo.
echo ======== DONE: firmware flashed and running ========
pause
