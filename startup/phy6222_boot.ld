/**
 * \file phy6222_boot.ld
 * \brief Boot 镜像链接脚本(全部运行在 SRAM)
 *
 * Boot 由 ROM 依据 0x11002000 的引导信息从 Flash 搬进 SRAM,因此
 * 镜像的运行地址即 SRAM 地址(VMA == LMA),下载工具负责把 SRAM 段
 * 落到 Flash 并在引导信息里登记。
 *
 * 内存划分:
 *   0x1FFF1838  Boot 主体(向量表 + 代码 + 数据)
 *   0x1FFFF400  搬运/跳转代码(APP 映像写入 SRAM 后仍有效)
 *   0x20000000  栈顶
 */
ENTRY(Reset_Handler)

MEMORY
{
    sram   (rwx) : ORIGIN = 0x1FFF1838, LENGTH = 0x0000DBC8
    loader (rwx) : ORIGIN = 0x1FFFF400, LENGTH = 0x00000400
}

_estack = 0x20000000;

SECTIONS
{
    .boot_image :
    {
        . = ALIGN(4);
        KEEP(*(.vectors))
        *(.text)
        *(.text.*)
        *(_section_sram_code_)
        *(_section_standby_code_)
        *(.rodata)
        *(.rodata.*)
        . = ALIGN(4);
        __data_start = .;
        *(.data)
        *(.data.*)
        . = ALIGN(4);
        __data_end = .;
    } > sram

    /* 必须在 APP 装载时存活:只允许不访问自身数据的短小函数 */
    .boot_loader :
    {
        . = ALIGN(4);
        KEEP(*(.boot_loader_area))
        . = ALIGN(4);
    } > loader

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

    /* 兜底:未被上面规则覆盖的可执行段 */
    .boot_text_rest :
    {
        *(.text.*)
        *(.rodata.*)
        *(_section_xip_code_)
    } > sram

    __data_load = __data_start;

    ASSERT(__bss_end <= 0x1FFFF400, "Boot 的 SRAM 占用超过预留区")
    ASSERT(SIZEOF(.boot_loader) <= 0x400, "Boot 搬运代码超过 1KB")
    ASSERT(ADDR(.boot_text_rest) + SIZEOF(.boot_text_rest) <= 0x1FFFF400, "Boot 代码越界")

    /DISCARD/ :
    {
        *(.ARM.attributes)
        *(.comment)
    }
}
