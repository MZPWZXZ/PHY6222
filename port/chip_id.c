/**
 * \file chip_id.c
 * \brief 芯片 MAddr 的 one-hot 解码实现
 *
 * 原厂 `flash.c` 的 `read_chip_mAddr()` 调用
 * `chip_id_one_bit_hot_convter()`,该函数的实现在原厂 `lib/rf.lib` 中。
 * 为了让 Boot 不必链接整个 RF 库(会引入 RF/协议栈代码),这里按
 * `rf.lib` 中 `patch.o` 的机器码(0x46~0x6A)等价实现该函数:
 *
 *   - 低 16 位与高 16 位各是一个 one-hot 编码的半字节;
 *   - 两者都恰好 1 位为 1 → 输出 (高索引 << 4) | 低索引,返回 VALID;
 *   - 两者都是全 1(0xFFFF)→ 返回 EMPTY;
 *   - 其它情况 → 返回 INVALID。
 */
#include "bus_dev.h"
#include "flash.h"

/**
 * \brief 把 one-hot 编码的 32 位字转换为一个字节
 * \param b 输出字节
 * \param w Flash 中的编码字
 * \return CHIP_ID_VALID / CHIP_ID_EMPTY / CHIP_ID_INVALID
 */
CHIP_ID_STATUS_e chip_id_one_bit_hot_convter(uint8_t *b, uint32_t w)
{
    uint32_t low = w & 0xFFFFUL;
    uint32_t high = (w >> 16) & 0xFFFFUL;
    uint8_t low_cnt = 0U;
    uint8_t high_cnt = 0U;
    uint8_t low_idx = 0xFFU;
    uint8_t high_idx = 0xFFU;
    uint8_t i;

    for (i = 0U; i < 16U; i++)
    {
        if ((low & (1UL << i)) != 0UL)
        {
            low_cnt++;
            if (low_cnt == 1U)
            {
                low_idx = i;
            }
        }
        if ((high & (1UL << i)) != 0UL)
        {
            high_cnt++;
            if (high_cnt == 1U)
            {
                high_idx = i;
            }
        }
    }

    if (low_cnt == 1U)
    {
        if (high_cnt != 1U)
        {
            return CHIP_ID_INVALID;
        }
        *b = (uint8_t)((high_idx << 4) | low_idx);
        return CHIP_ID_VALID;
    }

    if ((low_cnt == 16U) && (high_cnt == 16U))
    {
        return CHIP_ID_EMPTY;
    }

    return CHIP_ID_INVALID;
}
