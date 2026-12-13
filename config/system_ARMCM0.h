/**
 * \file system_ARMCM0.h
 * \brief 最小 SystemInit/SystemCoreClock 声明
 *
 * 原厂 SDK 的 components/arch/cm0/core_bumbee_m0.h 需要该头文件,但它由
 * Keil CMSIS Device Pack 提供、并不在 SDK 压缩包内。PHY6222 的时钟初始化
 * 实际由 ROM 中的 clk_init() 完成,这里的 SystemInit() 只是链接占位。
 */
#ifndef SYSTEM_ARMCM0_H
#define SYSTEM_ARMCM0_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

extern uint32_t SystemCoreClock;

void SystemInit(void);
void SystemCoreClockUpdate(void);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_ARMCM0_H */
