@echo off
rem Uklanja Flight Planner. Sacuvani planovi ostaju u folderu %LOCALAPPDATA%\FlightPlannerNatID.
rem Windows program poznaje po oznaci u registru, a nju nalazimo po nazivu programa.
cd /d "%TEMP%"
set "PRODUCT="
for /f "delims=" %%K in ('reg query "HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall" /s /f "Flight Planner" /d /e /reg:64 ^| findstr /b /i "HKEY"') do set "PRODUCT=%%~nxK"
if defined PRODUCT (
    start "" msiexec.exe /x %PRODUCT%
) else (
    echo Flight Planner nije instaliran.
    pause
)
