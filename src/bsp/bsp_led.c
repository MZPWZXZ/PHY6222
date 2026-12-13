/**
 * \file bsp_led.c
 * \brief 板载指示灯
 */
#include "bsp_led.h"
#include "board.h"
#include "gpio.h"

/**
 * \brief 初始化 LED 引脚为推挽输出
 * \param None
 * \return 0 成功
 */
int bsp_led_init(void)
{
    int ret;

    ret = hal_gpio_pin_init(BOARD_LED_PIN, GPIO_OUTPUT);
    if (ret != 0)
    {
        return ret;
    }
    hal_gpio_fast_write(BOARD_LED_PIN, BOARD_LED_ACTIVE_HIGH ? 0 : 1);
    return 0;
}

/**
 * \brief 点亮 / 熄灭 LED
 * \param on 1 点亮
 * \return None
 */
void bsp_led_set(int on)
{
#if BOARD_LED_ACTIVE_HIGH
    hal_gpio_fast_write(BOARD_LED_PIN, (on != 0) ? 1 : 0);
#else
    hal_gpio_fast_write(BOARD_LED_PIN, (on != 0) ? 0 : 1);
#endif
}

/**
 * \brief 翻转 LED
 * \param None
 * \return None
 */
void bsp_led_toggle(void)
{
    if (hal_gpio_read(BOARD_LED_PIN))
    {
        hal_gpio_fast_write(BOARD_LED_PIN, 0);
    }
    else
    {
        hal_gpio_fast_write(BOARD_LED_PIN, 1);
    }
}
