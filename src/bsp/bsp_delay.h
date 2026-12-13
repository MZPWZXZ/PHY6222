/**
 * \file bsp_delay.h
 * \brief 忙延时(BSP 层,给无 RTOS 的裸机应用使用)
 */
#ifndef PHY6222_BSP_DELAY_H
#define PHY6222_BSP_DELAY_H

#include <stdint.h>

/**
 * \brief 毫秒级忙延时(基于 16MHz 主频标定,精度约 ±10%)
 * \param ms 毫秒数
 * \return None
 */
void bsp_delay_ms(uint32_t ms);

#endif /* PHY6222_BSP_DELAY_H */
