/**
 * \file boot_image.c
 * \brief APP 镜像校验与装载
 *
 * APP 镜像格式见 shared/image.h;校验流程:
 *   1. 头部 magic/version/size 合法性;
 *   2. 载荷 CRC32(与 tools/mkimage.py 一致)。
 */
#include "boot_image.h"
#include "image.h"
#include "flash_map.h"
#include "crc32.h"

/**
 * \brief 读取 APP 镜像头(Flash 中的镜像头固定位于分区起始处)
 * \param None
 * \return 头部指针
 */
static const phy6222_image_hdr_t *boot_hdr(void)
{
    return (const phy6222_image_hdr_t *)PHY6222_APP_FLASH_BASE;
}

/**
 * \brief 校验 APP 镜像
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
 * \brief 镜像总长度(调试打印用)
 * \param None
 * \return 字节数
 */
uint32_t boot_image_total_size(void)
{
    return boot_hdr()->image_size;
}

/**
 * \brief 搬运 SRAM 段并跳到 APP(必须放在不被覆盖的区域)
 * \param dst 运行地址(0x1FFF1838)
 * \param src Flash 装载地址
 * \param bytes 长度
 * \return 不返回
 */
__attribute__((section(".boot_loader_area"), noinline, noreturn, used))
static void boot_loader_copy_and_jump(uint32_t dst, const uint32_t *src, uint32_t bytes)
{
    uint32_t i;

    for (i = 0U; i < (bytes / 4U); i++)
    {
        ((uint32_t *)dst)[i] = src[i];
    }

    __asm volatile ("cpsid i" ::: "memory");
    __asm volatile ("dsb" ::: "memory");

    {
        uint32_t sp = ((const volatile uint32_t *)dst)[0];
        uint32_t pc = ((const volatile uint32_t *)dst)[1];

        __asm volatile ("msr msp, %0" : : "r" (sp) : "memory");
        ((void (*)(void))pc)();
    }

    for (;;)
    {
    }
}

/**
 * \brief 装载并跳转 APP
 * \param None
 * \return 不返回
 */
void boot_image_boot(void)
{
    const phy6222_image_hdr_t *hdr = boot_hdr();

    boot_loader_copy_and_jump(hdr->sram_run, (const uint32_t *)hdr->sram_lma, hdr->sram_size);
}
