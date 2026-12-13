/**
 * \file rom_globals.c
 * \brief 原厂驱动依赖的全局变量定义
 *
 * 这两个变量在原厂示例里由 main.c 定义,供 watchdog/pwrmgr 驱动使用。
 * 本工程不编译 pwrmgr.c,因此在独立文件里给出定义,避免在多个 main.c
 * 里重复定义。
 */
#include "bus_dev.h"
#include "pwrmgr.h"
#include "clock.h"

/* watchdog.c 用它判断 32K 时钟源;必须与 bsp_clock_init() 的选择一致 */
volatile uint8 g_clk32K_config = CLK_32K_RCOSC;

/* watchdog.c 唤醒后恢复时钟门控用;初值取原厂默认配置 */
uint32_t s_config_swClk1 = DEF_CLKG_CONFIG_1;
