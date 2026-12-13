/**
 * \file flash_map.h
 * \brief PHY6222 地址与 Flash 分区的**唯一来源**
 *
 * PHY6222 的启动模型(与原厂 SDK 一致):
 *   1. 复位后先执行片内 96KB ROM;
 *   2. ROM 读取 Flash 0x11002000 处的引导信息,把镜像中的 SRAM 段搬到
 *      0x1FFF1838 并跳转(向量表前两个字 = 初始 SP / 复位入口);
 *   3. 0x1FFF0000~0x1FFF1837 为 ROM 跳转表与全局配置区,应用镜像**不得**占用;
 *   4. Boot 与 APP 都运行在 SRAM,Flash 只承担"存放"角色;
 *   5. APP 的存放分区固定从 0x11011000 开始(与原厂单 bank 布局一致),
 *      由本工程的 Boot 负责校验和搬运。
 *
 * 注意:Boot 镜像自身的 SRAM 段落在 Flash 的哪个区域,由**原厂下载工具**
 * 决定(它会同时生成 0x11002000 的引导信息)。本工程不手工构造该引导扇区,
 * 因此不对 Boot 的落盘地址做假设,只要求不与 APP 分区(0x11011000 起)重叠。
 */
#ifndef PHY6222_FLASH_MAP_H
#define PHY6222_FLASH_MAP_H

/* ---- Flash 物理地址 ----
 * 片内 Flash 经 SPIF 映射到 0x11000000,支持 XIP 执行。 */
#define PHY6222_FLASH_BASE      0x11000000UL
#define PHY6222_FLASH_SIZE      (512UL * 1024UL)

/* ---- SRAM ----
 * 0x1FFF0000~0x1FFFFFFF 共 64KB:
 *   0x1FFF0000  0x400B  ROM 跳转表(jump table)
 *   0x1FFF0400  0x400B  全局配置区(global config)
 *   0x1FFF1838  ...     镜像运行区(向量表在这里)
 *   0x1FFFF400  0x400B  Boot 搬运代码(APP 映像不得覆盖)
 *   0x20000000  栈顶(向下生长) */
#define PHY6222_SRAM_BASE       0x1FFF0000UL
#define PHY6222_SRAM_SIZE       (64UL * 1024UL)
#define PHY6222_JUMP_TABLE_BASE 0x1FFF0000UL
#define PHY6222_GLOBAL_CFG_BASE 0x1FFF0400UL
#define PHY6222_BOOT_LOADER_BASE 0x1FFFF400UL

/* 应用的运行/装载地址:ROM 与 Boot 都按该地址搬运 SRAM 段 */
#define PHY6222_APP_RUN_BASE    0x1FFF1838UL
#define PHY6222_APP_RUN_SIZE    0x0000DBC8UL   /* 到 0x1FFFF400 为止 */

/* ---- APP 分区 0x11011000 ~ 0x1101FFFF(60KB) ----
 * 0x11011000  镜像头(128B)
 * 0x11011080  SRAM 段(由 Boot 搬到 0x1FFF1838) */
#define PHY6222_APP_FLASH_BASE  0x11011000UL
#define PHY6222_APP_FLASH_SIZE  0x0000F000UL
#define PHY6222_APP_HEADER_SIZE 0x00000080UL
#define PHY6222_APP_SRAM_LMA    (PHY6222_APP_FLASH_BASE + PHY6222_APP_HEADER_SIZE)

/* 厂商保留/校准区(供参考,本工程不写入) */
#define PHY6222_ROM_BOOTINFO_1ST 0x11002000UL
#define PHY6222_ROM_BOOTINFO_2ND 0x11003000UL
#define PHY6222_RF_CAL_BASE      0x11004000UL
#define PHY6222_FLASH_UCDS_BASE  0x11005000UL
#define PHY6222_NVM_BASE         0x11020000UL

/* 向量表布局:[0]=初始 SP,[4]=复位入口 */
#define PHY6222_VECTOR_SP_OFFSET    0U
#define PHY6222_VECTOR_RESET_OFFSET 4U

#endif /* PHY6222_FLASH_MAP_H */
