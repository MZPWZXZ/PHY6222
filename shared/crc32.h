/**
 * \file crc32.h
 * \brief CRC32(IEEE 802.3,反射多项式 0xEDB88320)接口
 *
 * 用于镜像完整性校验;Boot 与打包工具(tools/mkimage.py)使用同一算法。
 */
#ifndef PHY6222_CRC32_H
#define PHY6222_CRC32_H

#include <stdint.h>

/** \brief 计算一段数据的 CRC32 \param data 数据首地址 \param len 长度 \return CRC32 值 */
uint32_t crc32_calc(const uint8_t *data, uint32_t len);

#endif /* PHY6222_CRC32_H */
