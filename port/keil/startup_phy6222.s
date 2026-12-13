;/**************************************************************************//**
; * @file     startup_phy6222.s
; * @brief    PHY6222 Keil(ARMCC)启动文件
; *
; * 与 GCC 版 port/phy6222_startup.S 等价:
; *   - 向量表放在镜像起始( scatter 中 RESET +First,地址 0x1FFF1838);
; *   - [0] = 初始 MSP,[4] = Reset_Handler;
; *   - Reset_Handler 交给 C 库的 __main 完成 RW/ZI 初始化后进入 main()。
; *
; * PHY6222(Cortex-M0)没有 VTOR,异常向量固定来自 ROM,应用中断通过
; * ROM 跳转表(0x1FFF0000)分发,因此这里不设置 VTOR。
; ******************************************************************************/

        PRESERVE8
        THUMB

; <h> Stack Configuration
;   <o> Stack Size (in Bytes) <0x0-0xFFFFFFFF:8>
; </h>
Stack_Size      EQU     0x00000800

                AREA    STACK, NOINIT, READWRITE, ALIGN=3
Stack_Mem       SPACE   Stack_Size
__initial_sp

; <h> Vector Table
; </h>
                AREA    RESET, DATA, READONLY
                EXPORT  __Vectors
                EXPORT  __Vectors_End
                EXPORT  __Vectors_Size

__Vectors       DCD     __initial_sp            ; 0x00 初始 MSP
                DCD     Reset_Handler           ; 0x04 复位入口
                DCD     NMI_Handler
                DCD     HardFault_Handler
                DCD     0
                DCD     0
                DCD     0
                DCD     0
                DCD     0
                DCD     0
                DCD     0
                DCD     0
                DCD     0
                DCD     0
                DCD     0
                DCD     0
                ; IRQ 0..31:由 ROM 跳转表分发,这里占位
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
                DCD     Default_Handler
__Vectors_End
__Vectors_Size  EQU     __Vectors_End - __Vectors

                AREA    |.text|, CODE, READONLY
                THUMB
                REQUIRE8
                PRESERVE8

Reset_Handler   PROC
                EXPORT  Reset_Handler           [WEAK]
                IMPORT  __main
                LDR     R0, =__main
                BX      R0
                ENDP

Default_Handler PROC
                EXPORT  NMI_Handler             [WEAK]
                EXPORT  HardFault_Handler       [WEAK]
NMI_Handler
HardFault_Handler
                B       .
                ENDP

                ALIGN
                END
