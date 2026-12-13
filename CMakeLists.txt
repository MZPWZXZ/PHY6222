# ---------------------------------------------------------------------------
# PHY6222 固件工程顶层构建脚本
#
#   phy6222_boot : Boot 镜像(串口 IAP + 校验/跳转),运行于 SRAM
#   phy6222_app  : APP 镜像,运行于 SRAM,由 Boot 装载
#
# 依赖:CMake >= 3.20 + arm-none-eabi-gcc(见 cmake/arm-none-eabi-gcc.cmake)
# 产物:build/*.elf/.map;dist/*.hex;dist/phy6222_app.bin(带镜像头)
# ---------------------------------------------------------------------------
cmake_minimum_required(VERSION 3.20)

project(phy6222_fw
        VERSION 0.1.0
        DESCRIPTION "PHY6222 firmware: bootloader + application"
        LANGUAGES C ASM)

if(NOT CMAKE_TOOLCHAIN_FILE)
    message(FATAL_ERROR "请使用交叉工具链配置,例如:\n"
            "  cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi-gcc.cmake")
endif()

set(SOURCE_DIR   ${CMAKE_CURRENT_SOURCE_DIR})
set(SDK_DIR      ${SOURCE_DIR}/third_party/phy62xx_sdk)
set(CMSIS_DIR    ${SOURCE_DIR}/third_party/cmsis)
set(DIST_DIR     ${SOURCE_DIR}/dist)
set(TOOLS_DIR    ${SOURCE_DIR}/tools)

# ---- Python(APP 镜像打包) ----
find_program(PYTHON3_EXECUTABLE NAMES python3 python py)
if(NOT PYTHON3_EXECUTABLE)
    message(WARNING "未找到 Python,APP 镜像打包步骤将被跳过")
endif()

# ---- 原厂 SDK 编译前缀(ARMCC 兼容宏 + 芯片配置宏) ----
# CMake 会对重复选项去重,因此只能向编译器传一个 -include
set(SDK_PREFIX_HEADER   ${SOURCE_DIR}/config/phy62xx_sdk_prefix.h)
set(ROM_SYMBOLS_SCRIPT  ${SOURCE_DIR}/port/rom_symbols.ld)

# ---- CPU 与通用编译选项 ----
add_compile_options(
    -mcpu=cortex-m0
    -mthumb
    -ffunction-sections
    -fdata-sections
    -fno-common
    -fno-builtin
    -std=gnu11
    -include ${SDK_PREFIX_HEADER}
)
add_compile_definitions(__GCC ARMCM0)

# ---- 原厂 SDK 头文件路径 ----
set(VENDOR_INCLUDE_DIRS
    ${CMSIS_DIR}/include
    ${SDK_DIR}/components/inc
    ${SDK_DIR}/components/arch/cm0
    ${SDK_DIR}/components/ble/include
    ${SDK_DIR}/components/ble/hci
    ${SDK_DIR}/components/ble/host
    ${SDK_DIR}/components/ble/controller
    ${SDK_DIR}/components/osal/include
    ${SDK_DIR}/components/libraries/crc16
    ${SDK_DIR}/misc
)
file(GLOB VENDOR_DRIVER_DIRS LIST_DIRECTORIES true ${SDK_DIR}/components/driver/*)
foreach(dir ${VENDOR_DRIVER_DIRS})
    if(IS_DIRECTORY ${dir})
        list(APPEND VENDOR_INCLUDE_DIRS ${dir})
    endif()
endforeach()

# ---- 工程自身头文件路径 ----
set(PROJECT_INCLUDE_DIRS
    ${SOURCE_DIR}/config
    ${SOURCE_DIR}/shared
    ${SOURCE_DIR}/src
    ${SOURCE_DIR}/src/bsp
    ${SOURCE_DIR}/src/app
    ${SOURCE_DIR}/boot
    ${SOURCE_DIR}/port
)

# ===========================================================================
# 1. 原厂驱动静态库(源码保持原样,编译时关闭警告)
# ===========================================================================
add_library(phy62xx_drv STATIC
    ${SDK_DIR}/components/driver/gpio/gpio.c
    ${SDK_DIR}/components/driver/uart/uart.c
    ${SDK_DIR}/components/driver/clock/clock.c
    ${SDK_DIR}/components/driver/flash/flash.c
    ${SDK_DIR}/components/driver/timer/timer.c
    ${SDK_DIR}/components/driver/watchdog/watchdog.c
)
target_include_directories(phy62xx_drv PUBLIC
    ${VENDOR_INCLUDE_DIRS}
    ${PROJECT_INCLUDE_DIRS}
)
target_compile_options(phy62xx_drv PRIVATE -w)

# ===========================================================================
# 2. BSP 层(板级支持包,基于原厂驱动)
# ===========================================================================
add_library(phy6222_bsp STATIC
    ${SOURCE_DIR}/src/bsp/bsp_clock.c
    ${SOURCE_DIR}/src/bsp/bsp_uart.c
    ${SOURCE_DIR}/src/bsp/bsp_led.c
    ${SOURCE_DIR}/src/bsp/bsp_delay.c
)
target_include_directories(phy6222_bsp PUBLIC ${PROJECT_INCLUDE_DIRS})
target_link_libraries(phy6222_bsp PUBLIC phy62xx_drv)
target_compile_options(phy6222_bsp PRIVATE -Wall -Wextra -Werror)

# ===========================================================================
# 3. 公共层(CRC/libc 支撑/低功耗桩)
# ===========================================================================
add_library(phy6222_platform STATIC
    ${SOURCE_DIR}/shared/crc32.c
    ${SOURCE_DIR}/port/libc_shim.c
    ${SOURCE_DIR}/port/pwrmgr_stub.c
)
target_include_directories(phy6222_platform PUBLIC ${PROJECT_INCLUDE_DIRS})
target_include_directories(phy6222_platform PRIVATE ${VENDOR_INCLUDE_DIRS})
target_compile_options(phy6222_platform PRIVATE -Wall -Wextra -Werror)

# ===========================================================================
# 4. 固件镜像
# ===========================================================================
function(phy6222_add_firmware TARGET_NAME LD_SCRIPT)
    add_executable(${TARGET_NAME}.elf
        ${SOURCE_DIR}/port/phy6222_startup.S
        ${ARGN}
    )
    target_include_directories(${TARGET_NAME}.elf PRIVATE ${PROJECT_INCLUDE_DIRS})
    target_link_libraries(${TARGET_NAME}.elf PRIVATE
        phy6222_bsp
        phy62xx_drv
        phy6222_platform
        gcc
    )
    target_compile_options(${TARGET_NAME}.elf PRIVATE -Wall -Wextra -Werror)

    target_link_options(${TARGET_NAME}.elf PRIVATE
        -mcpu=cortex-m0
        -mthumb
        -nostartfiles
        -nostdlib
        -Wl,--gc-sections
        -Wl,--no-warn-rwx-segments
        -Wl,-Map=${CMAKE_BINARY_DIR}/${TARGET_NAME}.map
        -T${LD_SCRIPT}
        -T${ROM_SYMBOLS_SCRIPT}
        -Wl,--print-memory-usage
    )

    add_custom_command(TARGET ${TARGET_NAME}.elf POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory ${DIST_DIR}
        COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${TARGET_NAME}.elf> ${DIST_DIR}/${TARGET_NAME}.hex
        COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${TARGET_NAME}.elf>
        COMMENT "生成 ${TARGET_NAME}.hex"
    )
endfunction()

# ---- Boot:SRAM 运行 + 串口 IAP ----
phy6222_add_firmware(phy6222_boot
    ${SOURCE_DIR}/startup/phy6222_boot.ld
    ${SOURCE_DIR}/boot/main.c
    ${SOURCE_DIR}/boot/boot_image.c
    ${SOURCE_DIR}/boot/boot_iap.c
)

# ---- APP:SRAM 运行,由 Boot 装载 ----
phy6222_add_firmware(phy6222_app
    ${SOURCE_DIR}/startup/phy6222_app.ld
    ${SOURCE_DIR}/src/main.c
    ${SOURCE_DIR}/src/app/app_demo.c
)

# APP 镜像打包:加 128 字节镜像头,输出 bin(供 IAP)与 hex(供烧录)
if(PYTHON3_EXECUTABLE)
    add_custom_command(TARGET phy6222_app.elf POST_BUILD
        COMMAND ${PYTHON3_EXECUTABLE} ${TOOLS_DIR}/mkimage.py
                --elf      $<TARGET_FILE:phy6222_app.elf>
                --objcopy  ${CMAKE_OBJCOPY}
                --out      ${DIST_DIR}/phy6222_app.bin
                --hex      ${DIST_DIR}/phy6222_app.hex
        COMMENT "打包 APP 镜像(镜像头 + SRAM 段)"
    )
endif()

add_custom_target(firmware DEPENDS phy6222_boot.elf phy6222_app.elf)
