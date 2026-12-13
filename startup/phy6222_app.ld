/**
 * \file phy6222_app.ld
 * \brief APP 镜像链接脚本(整体运行在 SRAM)
 *
 * PHY6222 的运行模型与原厂 SDK 一致:镜像的**运行地址就是 SRAM 地址**,
 * 由 Boot(或 ROM 下载工具)把镜像搬进 SRAM 后跳转,因此这里 VMA == LMA。
 * 这样 objcopy 生成的 RAW bin 就是"0x1FFF1838 起的逐字节映像",
 * tools/mkimage.py 再为它加上镜像头,写入 Flash 0x11011000。
 *
 * 内存划分:
 *   0x1FFF1838  镜像起点(向量表:SP + 复位入口)
 *   ...         代码/只读数据/.data
 *   .bss        不占镜像,启动时清零
 *   0x1FFFF400  Boot 的搬运代码(APP 映像不得覆盖)
 *   0x20000000  栈顶
 */
ENTRY(Reset_Handler)

MEMORY
{
    sram (rwx) : ORIGIN = 0x1FFF1838, LENGTH = 0x0000DBC8
}

_estack = 0x20000000;

SECTIONS
{
    .app_image :
    {
        . = ALIGN(4);
        __app_image_start = .;
        KEEP(*(.vectors))
        *(.text)
        *(.text.*)
        *(_section_sram_code_)
        *(_section_standby_code_)
        *(.rodata)
        *(.rodata.*)
        *(.glue_7)
        *(.glue_7t)
        . = ALIGN(4);
        __data_start = .;
        *(.data)
        *(.data.*)
        . = ALIGN(4);
        __data_end = .;
        __app_image_end = .;
    } > sram

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        __bss_start = .;
        *(.bss)
        *(.bss.*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > sram

    /* 兼容未覆盖的可执行段 */
    .app_text_rest :
    {
        *(.text.*)
        *(.rodata.*)
        *(_section_xip_code_)
        . = ALIGN(4);
    } > sram

    __data_load = __data_start;
    __app_sram_lma = 0x11011080;
    __app_sram_size = SIZEOF(.app_image) + SIZEOF(.app_text_rest);

    ASSERT(__app_image_end <= 0x1FFFF400, "APP 的 SRAM 映像超过 55KB")
    ASSERT(__bss_end <= 0x1FFFF400, "APP 的 .bss 超过预留区域")

    /DISCARD/ :
    {
        *(.ARM.attributes)
        *(.comment)
    }
}
