@echo off
setlocal
set "OC=D:\chatgpt file\2026-12-12\3d-2-5d\work\P1\OpenOCD"
set "UV=D:\UV4\UV4.exe"
pushd "%~dp0Code\MDK-ARM" || exit /b 1
if not exist "%UV%" goto missing
if not exist "%OC%\bin\openocd.exe" goto missing
if not exist "VoltageMonitor.uvprojx" goto missing
echo Rebuild VoltageMonitor and overwrite the STM32 flash via ST-LINK.
if /I not "%~1"=="--confirmed" choice /c YN /m "Continue"
if errorlevel 2 goto cancel
start "" /wait "%UV%" -r VoltageMonitor.uvprojx -o Rebuild.log
if errorlevel 2 goto failed
findstr /C:"0 Error(s)" Rebuild.log >nul
if errorlevel 1 goto failed
if not exist "KeilObjects\VoltageMonitor.hex" goto failed
"%OC%\bin\openocd.exe" -s "%OC%\share\openocd\scripts" -f interface/stlink.cfg -f target/stm32f1x.cfg -c "gdb_port disabled; tcl_port disabled; telnet_port disabled; adapter speed 500; init; program KeilObjects/VoltageMonitor.hex verify reset; shutdown"
if errorlevel 1 goto failed
echo VoltageMonitor - Flash verified OK.
popd
if /I not "%~1"=="--confirmed" pause
exit /b 0
:missing
echo Keil, OpenOCD or project file missing.
goto stop
:failed
echo Check Rebuild.log and the ST-LINK connection.
:stop
popd
if /I not "%~1"=="--confirmed" pause
exit /b 1
:cancel
popd
exit /b 0
