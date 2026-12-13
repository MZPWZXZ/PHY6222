@echo off
rem ---------------------------------------------------------------------------
rem PHY6222 一键构建脚本(Windows)
rem   build.bat            构建 Debug
rem   build.bat release    构建 Release
rem   build.bat clean      清理构建目录
rem ---------------------------------------------------------------------------
setlocal

set ROOT=%~dp0
set BUILD_DIR=%ROOT%build
set CMAKE=cmake

if /I "%~1"=="clean" (
    if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
    if exist "%ROOT%dist" rmdir /s /q "%ROOT%dist"
    echo [clean] done
    exit /b 0
)

set BUILD_TYPE=Debug
if /I "%~1"=="release" set BUILD_TYPE=Release

where %CMAKE% >nul 2>nul
if errorlevel 1 (
    echo [error] 未找到 cmake,请先安装 CMake 并加入 PATH
    exit /b 1
)

if not exist "%BUILD_DIR%" (
    %CMAKE% -S "%ROOT%." -B "%BUILD_DIR%" -G "MinGW Makefiles" ^
        -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi-gcc.cmake ^
        -DCMAKE_BUILD_TYPE=%BUILD_TYPE%
    if errorlevel 1 exit /b 1
)

%CMAKE% --build "%BUILD_DIR%" --parallel
if errorlevel 1 exit /b 1

echo.
echo [done] 产物:
echo   %ROOT%dist\phy6222_boot.hex   Boot 镜像(含 SRAM 段,用原厂下载工具烧录)
echo   %ROOT%dist\phy6222_app.img    APP 镜像(带镜像头,可用 Boot 串口 IAP 升级)
endlocal
