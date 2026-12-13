/**
 * \file boot_image.c
 * \brief APP 闀滃儚鏍￠獙涓庤杞? *
 * APP 闀滃儚鏍煎紡瑙?shared/image.h;鏍￠獙娴佺▼:
 *   1. 澶撮儴 magic/version/size 鍚堟硶鎬?
 *   2. 杞借嵎 CRC32(涓?tools/mkimage.py 涓€鑷?銆? */
#include "boot_image.h"
#include "image.h"
#include "flash_map.h"
#include "crc32.h"
#include "bus_dev.h"

/**
 * \brief 璇诲彇 APP 闀滃儚澶?Flash 涓殑闀滃儚澶村浐瀹氫綅浜庡垎鍖鸿捣濮嬪)
 * \param None
 * \return 澶撮儴鎸囬拡
 */
static const phy6222_image_hdr_t *boot_hdr(void)
{
    return (const phy6222_image_hdr_t *)PHY6222_APP_FLASH_BASE;
}

/**
 * \brief 鏍￠獙 APP 闀滃儚
 * \param None
 * \return boot_img_status_t
 */
boot_img_status_t boot_image_check(void)
{
    const phy6222_image_hdr_t *hdr = boot_hdr();
    uint32_t crc;
    const uint8_t *payload;

    if ((hdr->magic != PHY6222_IMG_MAGIC) ||
        (hdr->version != PHY6222_IMG_VERSION) ||
        (hdr->hdr_size != PHY6222_IMG_HDR_SIZE))
    {
        return BOOT_IMG_NO_HEADER;
    }

    if ((hdr->sram_lma != PHY6222_APP_SRAM_LMA) ||
        (hdr->sram_run != PHY6222_APP_RUN_BASE) ||
        (hdr->sram_size == 0U) ||
        (hdr->sram_size > 0x0000DBC8UL) ||
        (hdr->image_size > PHY6222_APP_FLASH_SIZE))
    {
        return BOOT_IMG_BAD_SIZE;
    }

    payload = (const uint8_t *)(PHY6222_APP_FLASH_BASE + PHY6222_APP_HEADER_SIZE);
    crc = crc32_calc(payload, hdr->image_size - PHY6222_IMG_HDR_SIZE);
    if (crc != hdr->payload_crc32)
    {
        return BOOT_IMG_BAD_CRC;
    }

    return BOOT_IMG_OK;
}

/**
 * \brief 闀滃儚鎬婚暱搴?璋冭瘯鎵撳嵃鐢?
 * \param None
 * \return 瀛楄妭鏁? */
uint32_t boot_image_total_size(void)
{
    return boot_hdr()->image_size;
}

/**
 * \brief 鎼繍 SRAM 娈靛苟璺冲埌 APP(蹇呴』鏀惧湪涓嶈瑕嗙洊鐨勫尯鍩?
 * \param dst 杩愯鍦板潃(0x1FFF1838)
 * \param src Flash 瑁呰浇鍦板潃
 * \param bytes 闀垮害
 * \return 涓嶈繑鍥? */
__attribute__((section("boot_loader_area"), noinline, noreturn, used))
static void boot_loader_copy_and_jump(uint32_t dst, const uint32_t *src, uint32_t bytes)
{
    uint32_t i;

    for (i = 0U; i < (bytes / 4U); i++)
    {
        ((uint32_t *)dst)[i] = src[i];
    }

    __disable_irq();
    __DSB();

    {
        uint32_t sp = ((const volatile uint32_t *)dst)[0];
        uint32_t pc = ((const volatile uint32_t *)dst)[1];

        __set_MSP(sp);
        ((void (*)(void))pc)();
    }

    for (;;)
    {
    }
}

/**
 * \brief 瑁呰浇骞惰烦杞?APP
 * \param None
 * \return 涓嶈繑鍥? */
void boot_image_boot(void)
{
    const phy6222_image_hdr_t *hdr = boot_hdr();

    boot_loader_copy_and_jump(hdr->sram_run, (const uint32_t *)hdr->sram_lma, hdr->sram_size);
}
