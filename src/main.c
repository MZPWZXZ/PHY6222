/**
 * \file main.c
 * \brief APP 入口:初始化 BSP 后进入应用主循环
 */
#include "bsp_clock.h"
#include "bsp_delay.h"
#include "bsp_led.h"
#include "bsp_uart.h"
#include "app_demo.h"

/**
 * \brief UART 接收回调:回显收到的字节
 * \param byte 收到的字节
 * \return None
 */
static void app_uart_rx(uint8_t byte)
{
    bsp_uart_putc(byte);
}

/**
 * \brief APP 主函数
 * \param None
 * \return 不返回
 */
int main(void)
{
    bsp_clock_init();
    if (bsp_uart_init(app_uart_rx) != 0)
    {
        /* 串口不可用时至少让 LED 保持闪烁,便于定位 */
    }
    (void)bsp_led_init();

    bsp_uart_puts("\r\n[PHY6222] app start\r\n");

    app_demo_run();
    for (;;)
    {
        /* app_demo_run() 不应返回 */
    }
}
