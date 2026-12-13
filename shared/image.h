/**
 * \file image.h
 * \brief APP 镜像头格式(Boot 与 APP 打包工具共享)
 *
 * 镜像在 Flash 中的布局(见 shared/flash_map.h):
 *
 *   0x11011000 +-----------------------------+
 *              | image_hdr_t (128 字节)      |
 *   0x11011080 +-----------------------------+
 *              | sram 段(向量表 + SRAM 代码)|  <- Boot 搬到 0x1FFF1838
 *              +-----------------------------+
 *              | .data 初值                  |  <- APP 启动时搬到 SRAM
 *              +-----------------------------+
 *              | .xip 代码/常量              |  <- 原地执行
 *              +-----------------------------+
 *
 * 头部只描述"需要搬运的部分",XIP 部分按链接地址原地执行。
 */
#ifndef PHY6222_IMAGE_H
#define PHY6222_IMAGE_H

#include <stdint.h>

#define PHY6222_IMG_MAGIC       0x41323650UL   /* "P62A" */
#define PHY6222_IMG_VERSION     1U
#define PHY6222_IMG_HDR_SIZE    128U

typedef struct
{
    uint32_t magic;          /**< 固定为 PHY6222_IMG_MAGIC */
    uint16_t version;        /**< 镜像格式版本 */
    uint16_t hdr_size;       /**< 头部长度,当前 128 */
    uint32_t sram_run;       /**< SRAM 段运行地址(0x1FFF1838) */
    uint32_t sram_lma;       /**< SRAM 段在 Flash 中的装载地址 */
    uint32_t sram_size;      /**< SRAM 段长度 */
    uint32_t image_size;     /**< 头部 + 全部载荷的总长度 */
    uint32_t payload_crc32;  /**< 载荷(紧跟头部之后)的 CRC32 */
    uint32_t build_id;       /**< 构建标识(时间戳),仅用于展示 */
    uint32_t reserved[24];   /**< 预留,填充到 128 字节 */
} phy6222_image_hdr_t;

#if defined(__GNUC__) && !defined(__CC_ARM) && \
    defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L)
_Static_assert(sizeof(phy6222_image_hdr_t) == PHY6222_IMG_HDR_SIZE,
               "镜像头大小与打包工具不一致");
#endif

#endif /* PHY6222_IMAGE_H */
