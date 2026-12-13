/**
 * \file main.c
 * \brief Boot 入口:初始化 -> 校验 APP -> 跳转或进入串口 IAP
 */
#include "boot_image.h"
#include "boot_iap.h"
#include "bsp_clock.h"
#include "bsp_led.h"
#include "bsp_uart.h"

/**
 * \brief Boot 主流程
 * \param None
 * \return 不返回
 */
int main(void)
{
    bsp_clock_init();
    boot_iap_init();
    (void)bsp_led_init();

    bsp_uart_puts("\r\n[PHY6222] boot v1.0\r\n");

    if (boot_image_check() == BOOT_IMG_OK)
    {
        bsp_uart_puts("[boot] app image valid, booting\r\n");
        (void)bsp_led_set(1);
        /* 上电后 300ms 内收到 'U' 则停留在 Boot 等待升级 */
        if (boot_iap_wait_request(300U) == 0)
        {
            boot_image_boot();
        }
        bsp_uart_puts("[boot] update requested\r\n");
        (void)bsp_led_set(0);
    }
    else
    {
        bsp_uart_puts("[boot] no valid app, waiting for IAP\r\n");
    }

    for (;;)
    {
        if (boot_iap_run() == IAP_OK)
        {
            bsp_uart_puts("[boot] update done, booting app\r\n");
            boot_image_boot();
        }
        bsp_uart_puts("[boot] update failed, retry\r\n");
    }
}
