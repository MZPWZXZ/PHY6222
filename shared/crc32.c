/**
 * \file crc32.c
 * \brief CRC32 实现(IEEE 802.3,反射多项式 0xEDB88320)
 *
 * 逐位实现,代码体积小,适合放在 Boot 的 SRAM 常驻区或 XIP 区。
 */
#include "crc32.h"

/**
 * \brief 计算一段数据的 CRC32
 * \param data 数据首地址
 * \param len  长度(字节)
 * \return CRC32 值(初值 0xFFFFFFFF,结果取反)
 */
__attribute__((section("_section_sram_code_")))
uint32_t crc32_calc(const uint8_t *data, uint32_t len)
{
    uint32_t crc = 0xFFFFFFFFUL;
    uint32_t i;
    uint8_t bit;

    for (i = 0; i < len; i++)
    {
        crc ^= data[i];
        for (bit = 0; bit < 8U; bit++)
        {
            if (crc & 1UL)
            {
                crc = (crc >> 1) ^ 0xEDB88320UL;
            }
            else
            {
                crc >>= 1;
            }
        }
    }

    return ~crc;
}
