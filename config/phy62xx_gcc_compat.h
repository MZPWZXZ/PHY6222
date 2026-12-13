/**
 * \file phy62xx_gcc_compat.h
 * \brief ARMCC 关键字到 GCC 的兼容宏
 *
 * 原厂 SDK 使用少量 ARMCC 专有关键字(见 types.h 的 ALIGN4_* 等)。
 * 本文件通过 -include 强制包含,使原厂源码无需修改即可被 GCC 编译。
 */
#ifndef PHY62XX_GCC_COMPAT_H
#define PHY62XX_GCC_COMPAT_H

#if defined(__GNUC__) && !defined(__CC_ARM)

#ifndef __align
#define __align(x) __attribute__((aligned(x)))
#endif

#ifndef __packed
#define __packed __attribute__((packed))
#endif

#ifndef __weak
#define __weak __attribute__((weak))
#endif

#ifndef __inline
#define __inline inline
#endif

#ifndef __forceinline
#define __forceinline inline __attribute__((always_inline))
#endif

#endif /* __GNUC__ && !__CC_ARM */

#endif /* PHY62XX_GCC_COMPAT_H */
