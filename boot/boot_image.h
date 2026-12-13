/**
 * \file boot_image.h
 * \brief Boot 侧镜像校验/装载/跳转
 */
#ifndef PHY6222_BOOT_IMAGE_H
#define PHY6222_BOOT_IMAGE_H

#include <stdint.h>

/** \brief 镜像校验结果 */
typedef enum
{
    BOOT_IMG_OK = 0,        /**< 头部与 CRC 均有效 */
    BOOT_IMG_NO_HEADER,     /**< 头部 magic/版本不正确 */
    BOOT_IMG_BAD_SIZE,      /**< 长度字段越界 */
    BOOT_IMG_BAD_CRC,       /**< 载荷 CRC 校验失败 */
} boot_img_status_t;

/**
 * \brief 校验 APP 镜像(头部 + CRC32)
 * \param None
 * \return boot_img_status_t
 */
boot_img_status_t boot_image_check(void);

/**
 * \brief 把 APP 的 SRAM 段搬到运行地址并跳转(不返回)
 *
 * 该函数位于 .boot_loader_area(0x1FFFF400),即使 SRAM 低端被 APP
 * 映像覆盖也仍然有效。
 * \param None
 * \return 不返回
 */
void boot_image_boot(void) __attribute__((noreturn));

/**
 * \brief 读取 APP 镜像头中的字段(调试/打印用)
 * \param total_size 输出镜像总长度,可为 NULL
 * \return magic 值
 */
uint32_t boot_image_total_size(void);

#endif /* PHY6222_BOOT_IMAGE_H */
