@echo off
setlocal

set "ROOT=%~dp0.."
set "BUILD=%ROOT%\build\win32"
if "%~1"=="" (set "CONFIG=Debug") else (set "CONFIG=%~1")

if not defined CMAKE_GENERATOR set "CMAKE_GENERATOR=Visual Studio 17 2022"

cmake -S "%ROOT%" -B "%BUILD%" -G "%CMAKE_GENERATOR%" -A Win32
if errorlevel 1 (
  echo.
  echo cmake failed. Install VS 2022 C++ workload or set CMAKE_GENERATOR, e.g.:
  echo   set CMAKE_GENERATOR=Visual Studio 16 2019
  exit /b 1
)

cmake --build "%BUILD%" --config "%CONFIG%" --target KingdomRush
if errorlevel 1 exit /b 1

echo Build completed: %BUILD%\bin\KingdomRush\%CONFIG%\KingdomRush.exe
