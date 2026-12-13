@echo off
setlocal
title SHEFFIELD 4X4 - build on Windows
cd /d "%~dp0"

echo ============================================================
echo   SHEFFIELD 4X4  -  building your VST3 (this takes 5-15 min)
echo ============================================================
echo.

where git >nul 2>nul
if errorlevel 1 goto :nogit
where cmake >nul 2>nul
if errorlevel 1 goto :nocmake

echo [1/2] Preparing the project (downloads JUCE the first time)...
cmake -S . -B build -A x64
if errorlevel 1 goto :fail

echo.
echo [2/2] Compiling (Release)...
cmake --build build --config Release --target Sheffield4x4_VST3 Sheffield4x4_Standalone --parallel
if errorlevel 1 goto :fail

echo.
echo ============================================================
echo   SUCCESS!  Your plugin is here:
echo   %~dp0build\Sheffield4x4_artefacts\Release\VST3\SHEFFIELD 4X4.vst3
echo.
echo   NEXT STEP: right-click  install_vst3.bat  and choose
echo              "Run as administrator"
echo ============================================================
pause
exit /b 0

:nogit
echo ERROR: Git is not installed (or not in PATH).
echo Install "Git for Windows" from https://git-scm.com/download/win  (accept all defaults),
echo then close this window and run this file again.
pause
exit /b 1

:nocmake
echo ERROR: CMake is not installed (or not in PATH).
echo Install CMake from https://cmake.org/download/  (Windows x64 Installer)
echo and tick "Add CMake to the system PATH for all users".
echo Then close this window and run this file again.
pause
exit /b 1

:fail
echo.
echo ERROR: the build failed. Scroll up to read the first line containing "error".
echo Make sure Visual Studio 2022 Community is installed with the
echo "Desktop development with C++" workload.
pause
exit /b 1
