/**
 * \file boot_iap.c
 * \brief 涓插彛 IAP:鎶婁富鏈轰笅鍙戠殑闀滃儚鍐欏叆 APP 鍒嗗尯
 *
 * 甯ф牸寮?璇﹁ docs/iap_protocol.md):
 *   HOST -> BOOT : 'U'                        璇锋眰鍗囩骇
 *   BOOT -> HOST : 'R'                        灏辩华
 *   HOST -> BOOT : u32 image_size, u32 crc32  (灏忕)
 *   BOOT -> HOST : 'A'                        鍙傛暟纭
 *   HOST -> BOOT : 杞借嵎,姣?512 瀛楄妭涓€鍧? *   BOOT -> HOST : 'K' / 'E'                  姣忓潡搴旂瓟
 *   BOOT -> HOST : 'D' / 'E'                  鏁翠綋鏍￠獙缁撴灉
 */
#include "boot_iap.h"
#include "bsp_uart.h"
#include "flash_map.h"
#include "image.h"
#include "crc32.h"
#include "flash.h"
#include "bus_dev.h"

#include <stddef.h>

#define IAP_CHUNK_SIZE      512U
#define IAP_RX_RING_SIZE    1024U
#define IAP_TIMEOUT_MS      5000U

static volatile uint8_t s_rx_ring[IAP_RX_RING_SIZE];
static volatile uint16_t s_rx_head;
static volatile uint16_t s_rx_tail;

/**
 * \brief UART 鎺ユ敹涓柇鍥炶皟:鍗曞瓧鑺傚叆鐜舰缂撳啿
 * \param byte 鏀跺埌鐨勫瓧鑺? * \return None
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
 * \brief 娉ㄥ唽 UART 鎺ユ敹鍥炶皟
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
 * \brief 绮楃暐姣寤舵椂(16MHz 涓嬬害 16000 娆″惊鐜?
 * \param ms 姣
 * \return None
 */
static void iap_delay_ms(uint32_t ms)
{
    volatile uint32_t i;

    while (ms-- > 0U)
    {
        for (i = 0U; i < 1600U; i++)
        {
            __NOP();
        }
    }
}

/**
 * \brief 鍙栦竴涓凡鎺ユ敹瀛楄妭
 * \param timeout_ms 瓒呮椂鏃堕棿
 * \return 0~255 涓烘暟鎹?-1 琛ㄧず瓒呮椂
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
 * \brief 璇?32 浣嶅皬绔暣鏁? * \param value 杈撳嚭
 * \param timeout_ms 瓒呮椂
 * \return 0 鎴愬姛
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
 * \brief 绛夊緟鍗囩骇璇锋眰
 * \param timeout_ms 绛夊緟鏃堕棿
 * \return 1 鏀跺埌 'U',0 瓒呮椂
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
 * \brief 鎿﹂櫎瑕嗙洊 [addr, addr+size) 鐨?4KB 鎵囧尯
 * \param addr 璧峰鍦板潃
 * \param size 闀垮害
 * \return 0 鎴愬姛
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
 * \brief 鎵ц涓€娆″畬鏁寸殑 IAP 浼氳瘽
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

    /* 鍥炶鏍￠獙:CRC 瑕嗙洊"杞借嵎"(澶撮儴涔嬪悗鐨勬暟鎹? */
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
