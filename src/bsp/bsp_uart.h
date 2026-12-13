/**
 * \file bsp_uart.h
 * \brief 调试串口(封装原厂 uart 驱动)
 */
#ifndef PHY6222_BSP_UART_H
#define PHY6222_BSP_UART_H

#include <stdint.h>

/**
 * \brief 初始化调试串口
 * \param rx_handler 收到字节时的回调,可为 NULL
 * \return 0 成功
 */
int bsp_uart_init(void (*rx_handler)(uint8_t byte));

/**
 * \brief 发送一段数据(阻塞)
 * \param data 数据首地址
 * \param len  长度
 * \return 0 成功
 */
int bsp_uart_write(const uint8_t *data, uint16_t len);

/**
 * \brief 发送字符串
 * \param str 以 '\0' 结尾的字符串
 * \return None
 */
void bsp_uart_puts(const char *str);

/**
 * \brief 发送单个字节
 * \param byte 字节
 * \return None
 */
void bsp_uart_putc(uint8_t byte);

#endif /* PHY6222_BSP_UART_H */
