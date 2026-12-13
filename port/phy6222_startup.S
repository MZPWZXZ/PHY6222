/**
 * \file phy6222_startup.S
 * \brief PHY6222 的 GCC 启动文件(复位入口 + 向量表)
 *
 * 与原厂 Keil 工程的关系:
 *   - 原厂 startup_ARMCM0.s 是 ARMCC 语法,且向量表名与芯片实际中断号不符;
 *   - 本文件是等价的 GNU as 实现,只保留启动所需内容;
 *   - PHY6222(ARMv6-M Cortex-M0)**没有 VTOR**,异常向量固定来自片内 ROM,
 *     应用的 ISR 通过 ROM 跳转表(0x1FFF0000)分发,因此这里不写 VTOR。
 *
 * 镜像入口约定:ROM / Boot / 调试器都把 0x1FFF1838 处的镜像头当作
 * "初始 MSP + 复位入口" 记录使用(见 shared/flash_map.h)。
 */
    .syntax unified
    .cpu    cortex-m0
    .thumb

/* ------------------------------------------------------------------ */
/* 向量表:16 个内核异常 + 32 个外设中断                               */
/* 本工程不使用 VTOR,该表仅作为镜像头与调试/加载约定存在。            */
/* ------------------------------------------------------------------ */
    .section .vectors, "a", %progbits
    .align  2
    .global __vectors
    .type   __vectors, %object
__vectors:
    .word   _estack                     /* 0x00: 初始 MSP */
    .word   Reset_Handler               /* 0x04: 复位入口 */
    .word   NMI_Handler
    .word   HardFault_Handler
    .word   0                           /* 保留 */
    .word   0                           /* 保留 */
    .word   0                           /* 保留 */
    .word   0                           /* 保留 */
    .word   0                           /* 保留 */
    .word   0                           /* 保留 */
    .word   0                           /* 保留 */
    .word   0                           /* SVCall:ROM 处理 */
    .word   0                           /* 保留 */
    .word   0                           /* 保留 */
    .word   0                           /* PendSV:ROM 处理 */
    .word   0                           /* SysTick:ROM 处理 */

    /* IRQ 0..31:全部交给 ROM 跳转表分发,这里置 0 占位 */
    .rept   32
    .word   0
    .endr
    .size   __vectors, . - __vectors

/* ------------------------------------------------------------------ */
/* 复位入口                                                            */
/* ------------------------------------------------------------------ */
    .section .text.Reset_Handler, "ax", %progbits
    .align  2
    .thumb_func
    .global Reset_Handler
    .type   Reset_Handler, %function
Reset_Handler:
    /* 1. 搬运 .data(装载地址在 Flash,运行地址在 SRAM) */
    ldr     r0, =__data_load
    ldr     r1, =__data_start
    ldr     r2, =__data_end
1:
    cmp     r1, r2
    bhs     2f
    ldr     r3, [r0]
    str     r3, [r1]
    adds    r0, r0, #4
    adds    r1, r1, #4
    b       1b

    /* 2. 清零 .bss */
2:
    ldr     r0, =__bss_start
    ldr     r1, =__bss_end
    movs    r3, #0
3:
    cmp     r0, r1
    bhs     4f
    str     r3, [r0]
    adds    r0, r0, #4
    b       3b

    /* 3. 进入 C 世界 */
4:
    bl      main
    b       .

    .size   Reset_Handler, . - Reset_Handler

/* ------------------------------------------------------------------ */
/* 默认异常处理:原地自陷便于调试定位                                    */
/* ------------------------------------------------------------------ */
    .section .text.Default_Handler, "ax", %progbits
    .align  2
    .thumb_func
    .global Default_Handler
    .type   Default_Handler, %function
Default_Handler:
    b       Default_Handler
    .size   Default_Handler, . - Default_Handler

    .weak   NMI_Handler
    .thumb_set NMI_Handler, Default_Handler
    .weak   HardFault_Handler
    .thumb_set HardFault_Handler, Default_Handler
