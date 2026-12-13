/**
 * \file boot_iap.c
 * \brief 串口 IAP:把主机下发的镜像写入 APP 分区
 *
 * 帧格式(详见 docs/iap_protocol.md):
 *   HOST -> BOOT : 'U'                        请求升级
 *   BOOT -> HOST : 'R'                        就绪
 *   HOST -> BOOT : u32 image_size, u32 crc32  (小端)
 *   BOOT -> HOST : 'A'                        参数确认
 *   HOST -> BOOT : 载荷,每 512 字节一块
 *   BOOT -> HOST : 'K' / 'E'                  每块应答
 *   BOOT -> HOST : 'D' / 'E'                  整体校验结果
 */
#include "boot_iap.h"
#include "bsp_uart.h"
#include "flash_map.h"
#include "image.h"
#include "crc32.h"
#include "flash.h"

#include <stddef.h>

#define IAP_CHUNK_SIZE      512U
#define IAP_RX_RING_SIZE    1024U
#define IAP_TIMEOUT_MS      5000U

static volatile uint8_t s_rx_ring[IAP_RX_RING_SIZE];
static volatile uint16_t s_rx_head;
static volatile uint16_t s_rx_tail;

/**
 * \brief UART 接收中断回调:单字节入环形缓冲
 * \param byte 收到的字节
 * \return None
 */
static void iap_rx_byte(uint8_t byte)
{
    uint16_t next = (uint16_t)((s_rx_head + 1U) % IAP_RX_RING_SIZE);

    if (next != s_rx_tail)
    {
        s_rx_ring[s_rx_head] = byte;
        s_rx_head = next;
    }
}

/**
 * \brief 注册 UART 接收回调
 * \param None
 * \return None
 */
void boot_iap_init(void)
{
    s_rx_head = 0U;
    s_rx_tail = 0U;
    (void)bsp_uart_init(iap_rx_byte);
}

/**
 * \brief 粗略毫秒延时(16MHz 下约 16000 次循环)
 * \param ms 毫秒
 * \return None
 */
static void iap_delay_ms(uint32_t ms)
{
    volatile uint32_t i;

    while (ms-- > 0U)
    {
        for (i = 0U; i < 1600U; i++)
        {
            __asm volatile ("nop");
        }
    }
}

/**
 * \brief 取一个已接收字节
 * \param timeout_ms 超时时间
 * \return 0~255 为数据,-1 表示超时
 */
static int iap_getc(uint32_t timeout_ms)
{
    uint32_t waited = 0U;

    for (;;)
    {
        if (s_rx_tail != s_rx_head)
        {
            uint8_t byte = s_rx_ring[s_rx_tail];
            s_rx_tail = (uint16_t)((s_rx_tail + 1U) % IAP_RX_RING_SIZE);
            return (int)byte;
        }
        if (waited >= timeout_ms)
        {
            return -1;
        }
        iap_delay_ms(1U);
        waited++;
    }
}

/**
 * \brief 读 32 位小端整数
 * \param value 输出
 * \param timeout_ms 超时
 * \return 0 成功
 */
static int iap_get_u32(uint32_t *value, uint32_t timeout_ms)
{
    uint32_t result = 0U;
    uint32_t i;

    for (i = 0U; i < 4U; i++)
    {
        int byte = iap_getc(timeout_ms);

        if (byte < 0)
        {
            return -1;
        }
        result |= ((uint32_t)(uint8_t)byte) << (8U * i);
    }
    *value = result;
    return 0;
}

/**
 * \brief 等待升级请求
 * \param timeout_ms 等待时间
 * \return 1 收到 'U',0 超时
 */
int boot_iap_wait_request(uint32_t timeout_ms)
{
    uint32_t waited = 0U;

    while (waited < timeout_ms)
    {
        int byte = iap_getc(1U);

        if (byte == 'U')
        {
            return 1;
        }
        if (byte < 0)
        {
            waited++;
        }
    }
    return 0;
}

/**
 * \brief 擦除覆盖 [addr, addr+size) 的 4KB 扇区
 * \param addr 起始地址
 * \param size 长度
 * \return 0 成功
 */
static int iap_erase_range(uint32_t addr, uint32_t size)
{
    uint32_t start = addr & ~0xFFFUL;
    uint32_t end = (addr + size + 0xFFFU) & ~0xFFFUL;
    uint32_t cur;

    for (cur = start; cur < end; cur += 0x1000UL)
    {
        if (hal_flash_erase_sector(cur) != 0)
        {
            return -1;
        }
    }
    return 0;
}

/**
 * \brief 执行一次完整的 IAP 会话
 * \param None
 * \return iap_result_t
 */
iap_result_t boot_iap_run(void)
{
    uint32_t image_size = 0U;
    uint32_t image_crc = 0U;
    uint32_t offset;
    uint8_t buf[IAP_CHUNK_SIZE];
    uint32_t crc;

    bsp_uart_putc('R');

    if ((iap_get_u32(&image_size, IAP_TIMEOUT_MS) != 0) ||
        (iap_get_u32(&image_crc, IAP_TIMEOUT_MS) != 0))
    {
        bsp_uart_putc('E');
        return IAP_ERR_TIMEOUT;
    }

    if ((image_size < PHY6222_IMG_HDR_SIZE) ||
        (image_size > PHY6222_APP_FLASH_SIZE) ||
        ((image_size % 4U) != 0U))
    {
        bsp_uart_putc('E');
        return IAP_ERR_PARAM;
    }

    if (iap_erase_range(PHY6222_APP_FLASH_BASE, image_size) != 0)
    {
        bsp_uart_putc('E');
        return IAP_ERR_FLASH;
    }

    bsp_uart_putc('A');

    for (offset = 0U; offset < image_size; offset += IAP_CHUNK_SIZE)
    {
        uint32_t remain = image_size - offset;
        uint32_t len = (remain < IAP_CHUNK_SIZE) ? remain : IAP_CHUNK_SIZE;
        uint32_t i;

        for (i = 0U; i < len; i++)
        {
            int byte = iap_getc(IAP_TIMEOUT_MS);

            if (byte < 0)
            {
                bsp_uart_putc('E');
                return IAP_ERR_TIMEOUT;
            }
            buf[i] = (uint8_t)byte;
        }

        if (hal_flash_write(PHY6222_APP_FLASH_BASE + offset, buf, len) != 0)
        {
            bsp_uart_putc('E');
            return IAP_ERR_FLASH;
        }
        bsp_uart_putc('K');
    }

    /* 回读校验:CRC 覆盖"载荷"(头部之后的数据) */
    crc = crc32_calc((const uint8_t *)(PHY6222_APP_FLASH_BASE + PHY6222_IMG_HDR_SIZE),
                     image_size - PHY6222_IMG_HDR_SIZE);
    if (crc != image_crc)
    {
        bsp_uart_putc('E');
        return IAP_ERR_CRC;
    }

    bsp_uart_putc('D');
    return IAP_OK;
}
