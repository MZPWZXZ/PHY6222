/**
 * \file bsp_clock.h
 * \brief 系统时钟初始化(封装原厂 clock 驱动)
 */
#ifndef PHY6222_BSP_CLOCK_H
#define PHY6222_BSP_CLOCK_H

/**
 * \brief 初始化系统时钟与 SPIF 缓存
 *
 * 内部调用原厂 clk_init()(ROM 提供)与 hal_spif_cache_init(),
 * 是任何外设初始化的前提。
 * \param None
 * \return None
 */
void bsp_clock_init(void);

/**
 * \brief 获取当前系统主频
 * \param None
 * \return Hz
 */
unsigned int bsp_clock_get_hz(void);

#endif /* PHY6222_BSP_CLOCK_H */
