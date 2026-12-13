@echo off
setlocal
title SHEFFIELD 4X4 - install VST3
cd /d "%~dp0"

net session >nul 2>&1
if errorlevel 1 (
    echo This installer needs administrator rights.
    echo Close this window, then RIGHT-CLICK install_vst3.bat and choose "Run as administrator".
    pause
    exit /b 1
)

set "PLUGIN=SHEFFIELD 4X4.vst3"
set "SRC="
if exist "%~dp0%PLUGIN%\" set "SRC=%~dp0%PLUGIN%"
if exist "%~dp0build\Sheffield4x4_artefacts\Release\VST3\%PLUGIN%\" set "SRC=%~dp0build\Sheffield4x4_artefacts\Release\VST3\%PLUGIN%"

if "%SRC%"=="" (
    echo Could not find "%PLUGIN%".
    echo Run build_windows.bat first, or put this file next to the "%PLUGIN%" folder.
    pause
    exit /b 1
)

set "DEST=%CommonProgramFiles%\VST3\%PLUGIN%"
echo Copying to: %DEST%
xcopy "%SRC%" "%DEST%\" /E /I /Y /Q
if errorlevel 1 (
    echo Copy failed.
    pause
    exit /b 1
)

echo.
echo DONE!  Now open Ableton Live 12 Lite:
echo   Settings ^> Plug-Ins ^> make sure "Use VST3 System Folders" is ON, then press "Rescan".
echo   Browser ^> Plug-Ins ^> look for SHEFFIELD 4X4 and drag it onto a MIDI track.
pause
