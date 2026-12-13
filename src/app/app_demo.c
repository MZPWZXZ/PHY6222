/**
 * \file app_demo.c
 * \brief 示例应用:LED 心跳 + 串口心跳打印
 *
 * 该文件是"应用层"示例,只调用 BSP 接口,不直接接触原厂驱动,
 * 便于替换成实际业务逻辑。
 */
#include "app_demo.h"
#include "bsp_delay.h"
#include "bsp_led.h"
#include "bsp_uart.h"

/**
 * \brief 应用主循环
 * \param None
 * \return 不返回
 */
void app_demo_run(void)
{
    unsigned int tick = 0U;

    for (;;)
    {
        bsp_led_toggle();
        bsp_uart_puts("[app] tick\r\n");
        tick++;
        if (tick == 0U)
        {
            bsp_uart_puts("[app] alive\r\n");
        }
        bsp_delay_ms(500U);
    }
}
