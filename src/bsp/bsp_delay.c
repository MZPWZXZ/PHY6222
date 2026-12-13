/**
 * \file bsp_delay.c
 * \brief 毫秒级忙延时
 *
 * 说明:该实现按 16MHz 主频标定,仅用于 LED 闪烁等非精确延时。
 * 需要精确计时时应使用原厂 timer 驱动或 RTC。
 */
#include "bsp_delay.h"

#define DELAY_LOOPS_PER_MS  1600U

/**
 * \brief 毫秒级忙延时
 * \param ms 毫秒数
 * \return None
 */
void bsp_delay_ms(uint32_t ms)
{
    volatile uint32_t i;

    while (ms-- > 0U)
    {
        for (i = 0U; i < DELAY_LOOPS_PER_MS; i++)
        {
            __asm volatile ("nop");
        }
    }
}
