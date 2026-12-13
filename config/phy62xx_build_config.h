/**
 * \file phy62xx_build_config.h
 * \brief 工程级编译配置(原厂 SDK 要求的全局宏集中在此定义)
 *
 * 原厂 SDK 的驱动源码通过一组全局宏选择芯片型号/封装/低功耗策略。
 * 这些宏原本写在 Keil 工程的 C/C++ 预处理定义里;移植到 GCC/CMake 后
 * 统一收敛到本文件,由构建系统用 -include 强制包含,避免改动原厂代码。
 */
#ifndef PHY62XX_BUILD_CONFIG_H
#define PHY62XX_BUILD_CONFIG_H

/* 目标芯片:PHY6222(ARM Cortex-M0,96KB ROM / 64KB SRAM / 512KB Flash) */
#define PHY_MCU_TYPE        MCU_BUMBEE_M0

/* 低功耗策略:本工程为常供电调试版本,不进入睡眠
 * (PWR_MODE_* 由原厂 pwrmgr.h 定义,这里只选择策略宏) */
#define CFG_SLEEP_MODE      PWR_MODE_NO_SLEEP

/* 日志等级:0=关闭 1=LOG 2=AT_LOG 3=全开(见 driver/log/log.h) */
#define DEBUG_INFO          0

/* 串口日志使用的 UART 序号 */
#define LOG_UART_INDEX      UART0

/* 不使用 ROM 日志接口 */
#define ENABLE_LOG_ROM      0

#endif /* PHY62XX_BUILD_CONFIG_H */
