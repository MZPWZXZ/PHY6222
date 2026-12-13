/**
 * \file bsp_delay.c
 * \brief 姣绾у繖寤舵椂
 *
 * 璇存槑:璇ュ疄鐜版寜 16MHz 涓婚鏍囧畾,浠呯敤浜?LED 闂儊绛夐潪绮剧‘寤舵椂銆? * 闇€瑕佺簿纭鏃舵椂搴斾娇鐢ㄥ師鍘?timer 椹卞姩鎴?RTC銆? */
#include "bsp_delay.h"
#include "bus_dev.h"

#define DELAY_LOOPS_PER_MS  1600U

/**
 * \brief 姣绾у繖寤舵椂
 * \param ms 姣鏁? * \return None
 */
void bsp_delay_ms(uint32_t ms)
{
    volatile uint32_t i;

    while (ms-- > 0U)
    {
        for (i = 0U; i < DELAY_LOOPS_PER_MS; i++)
        {
            __NOP();
        }
    }
}
