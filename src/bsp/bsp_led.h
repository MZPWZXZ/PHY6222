/**
 * \file bsp_led.h
 * \brief 板载指示灯(封装原厂 gpio 驱动)
 */
#ifndef PHY6222_BSP_LED_H
#define PHY6222_BSP_LED_H

/**
 * \brief 初始化 LED 引脚为推挽输出
 * \param None
 * \return 0 成功
 */
int bsp_led_init(void);

/**
 * \brief 点亮 / 熄灭 LED
 * \param on 1 点亮
 * \return None
 */
void bsp_led_set(int on);

/**
 * \brief 翻转 LED
 * \param None
 * \return None
 */
void bsp_led_toggle(void);

#endif /* PHY6222_BSP_LED_H */
