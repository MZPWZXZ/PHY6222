/**
 * \file bsp_uart.c
 * \brief 调试串口初始化与收发
 *
 * 底层使用原厂 components/driver/uart,不修改驱动实现。
 */
#include "bsp_uart.h"
#include "board.h"
#include "uart.h"

#include <stddef.h>

static void (*s_rx_handler)(uint8_t byte) = NULL;

/**
 * \brief 原厂 UART 事件回调:把接收到的字节转交 BSP 回调
 * \param pev 事件结构
 * \return None
 */
static void bsp_uart_evt(uart_Evt_t *pev)
{
    uint8_t i;

    if (pev == NULL)
    {
        return;
    }

    if ((pev->type == UART_EVT_TYPE_RX_DATA) ||
        (pev->type == UART_EVT_TYPE_RX_DATA_TO))
    {
        if (s_rx_handler == NULL)
        {
            return;
        }
        for (i = 0; i < pev->len; i++)
        {
            s_rx_handler(pev->data[i]);
        }
    }
}

/**
 * \brief 初始化调试串口
 * \param rx_handler 收到字节时的回调,可为 NULL
 * \return 0 成功
 */
int bsp_uart_init(void (*rx_handler)(uint8_t byte))
{
    uart_Cfg_t cfg;

    s_rx_handler = rx_handler;

    cfg.tx_pin = BOARD_UART_TX_PIN;
    cfg.rx_pin = BOARD_UART_RX_PIN;
    cfg.rts_pin = GPIO_DUMMY;
    cfg.cts_pin = GPIO_DUMMY;
    cfg.baudrate = BOARD_UART_BAUDRATE;
    cfg.use_fifo = TRUE;
    cfg.hw_fwctrl = FALSE;
    cfg.use_tx_buf = FALSE;
    cfg.parity = FALSE;
    cfg.evt_handler = bsp_uart_evt;

    return hal_uart_init(cfg, BOARD_UART_INDEX);
}

/**
 * \brief 发送一段数据(阻塞)
 * \param data 数据首地址
 * \param len  长度
 * \return 0 成功
 */
int bsp_uart_write(const uint8_t *data, uint16_t len)
{
    return hal_uart_send_buff(BOARD_UART_INDEX, (uint8_t *)data, len);
}

/**
 * \brief 发送字符串
 * \param str 以 '\0' 结尾的字符串
 * \return None
 */
void bsp_uart_puts(const char *str)
{
    uint16_t len = 0;

    if (str == NULL)
    {
        return;
    }
    while (str[len] != '\0')
    {
        len++;
    }
    (void)hal_uart_send_buff(BOARD_UART_INDEX, (uint8_t *)str, len);
}

/**
 * \brief 发送单个字节
 * \param byte 字节
 * \return None
 */
void bsp_uart_putc(uint8_t byte)
{
    (void)hal_uart_send_buff(BOARD_UART_INDEX, &byte, 1);
}
