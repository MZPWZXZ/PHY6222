/**
 * \file bsp_clock.c
 * \brief 系统时钟初始化
 *
 * 时钟树本身由 ROM 中的 clk_init() 完成(原厂设计),本文件只负责
 * 选择本板使用的主频/32K 时钟源,并使能 Flash 的 XIP 缓存。
 */
#include "bsp_clock.h"
#include "bus_dev.h"
#include "clock.h"
#include "flash.h"

/* 板上为 16MHz 晶振;若使用内部 RC,可改为 SYS_CLK_RC_32M */
#define BSP_SYSCLK_SEL      SYS_CLK_XTAL_16M
#define BSP_32K_SEL         CLK_32K_RCOSC

/**
 * \brief 初始化系统时钟与 SPIF 缓存
 * \param None
 * \return None
 */
void bsp_clock_init(void)
{
    clk_init(BSP_SYSCLK_SEL);
    hal_rtc_clock_config(BSP_32K_SEL);

    {
        xflash_Ctx_t cfg = {0};
        cfg.spif_ref_clk = SYS_CLK_RC_32M;
        cfg.rd_instr = XFRD_FCMD_READ_DUAL;
        hal_spif_cache_init(cfg);
    }
}

/**
 * \brief 获取当前系统主频
 * \param None
 * \return Hz
 */
unsigned int bsp_clock_get_hz(void)
{
    return (unsigned int)clk_get_pclk();
}
