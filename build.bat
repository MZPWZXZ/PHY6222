@echo off
rem ---------------------------------------------------------------------------
rem PHY6222 build script (Windows)
rem   build.bat            build Debug
rem   build.bat release    build Release
rem   build.bat clean      remove build/ and dist/
rem ---------------------------------------------------------------------------
setlocal

set ROOT=%~dp0
set BUILD_DIR=%ROOT%build

if /I "%~1"=="clean" goto :clean

set BUILD_TYPE=Debug
if /I "%~1"=="release" set BUILD_TYPE=Release

where cmake >nul 2>nul
if errorlevel 1 (
    echo [error] cmake not found in PATH
    exit /b 1
)

if not exist "%BUILD_DIR%\CMakeCache.txt" (
    echo [configure] %BUILD_TYPE%
    cmake -S "%ROOT%." -B "%BUILD_DIR%" -G "MinGW Makefiles" -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi-gcc.cmake -DCMAKE_BUILD_TYPE=%BUILD_TYPE%
    if errorlevel 1 exit /b 1
)

echo [build]
cmake --build "%BUILD_DIR%" --parallel
if errorlevel 1 exit /b 1

echo.
echo [done] outputs:
echo   %ROOT%dist\phy6222_boot.hex   boot image (flash with vendor tool)
echo   %ROOT%dist\phy6222_app.bin    full app image (serial IAP)
echo   %ROOT%dist\phy6222_app.hex    full app image (Intel HEX at 0x11011000)
exit /b 0

:clean
if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
if exist "%ROOT%dist" rmdir /s /q "%ROOT%dist"
echo [clean] done
exit /b 0
