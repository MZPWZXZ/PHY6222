/**
 * \file board.h
 * \brief 板级引脚映射与 BSP 对外接口
 *
 * 引脚为 PHY6222 官方评估板/常见模组的默认接法,
 * 移植到自制板时**只需要改这一个文件**与 bsp_*.c 的实现。
 */
#ifndef PHY6222_BOARD_H
#define PHY6222_BOARD_H

#include "gpio.h"
#include "uart.h"

/* ---- 调试串口 UART0 ---- */
#define BOARD_UART_INDEX        UART0
#define BOARD_UART_TX_PIN       GPIO_P09
#define BOARD_UART_RX_PIN       GPIO_P10
#define BOARD_UART_BAUDRATE     115200U

/* ---- 指示灯 ---- */
#define BOARD_LED_PIN           GPIO_P11
#define BOARD_LED_ACTIVE_HIGH   1

/* ---- 用户按键(低电平有效) ---- */
#define BOARD_KEY_PIN           GPIO_P14

#endif /* PHY6222_BOARD_H */
