/**
 * \file phy62xx_sdk_prefix.h
 * \brief 原厂 SDK 编译前缀头(由 -include 强制包含)
 *
 * 作用:
 *   1. 提供 ARMCC 关键字到 GCC 的兼容宏;
 *   2. 集中定义原厂 SDK 需要的芯片/低功耗配置宏。
 * CMake 只能向编译器传一个 -include,故合并到这里。
 */
#ifndef PHY62XX_SDK_PREFIX_H
#define PHY62XX_SDK_PREFIX_H

#include "phy62xx_gcc_compat.h"
#include "phy62xx_build_config.h"

#endif /* PHY62XX_SDK_PREFIX_H */
