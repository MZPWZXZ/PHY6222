;/**************************************************************************//**
; * @file     startup_phy6222.s
; * @brief    PHY6222 Keil (ARMCC) startup file
; *
; * Startup sequence:
; *   - vector table at image start (scatter: RESET +First at 0x1FFF1838);
; *   - [0] = initial MSP, [4] = Reset_Handler;
; *   - Reset_Handler jumps to C library __main, which copies RW data,
; *     zeroes ZI and calls main().
; *
; * PHY6222 (Cortex-M0) has no VTOR: exceptions are taken from ROM and
; * application interrupts are dispatched through the ROM jump table at
; * 0x1FFF0000, so VTOR is intentionally not configured here.
; *
; * NOTE: comments are ASCII only, armasm does not accept UTF-8 reliably.
; ******************************************************************************/

        PRESERVE8
        THUMB

; Stack configuration
Stack_Size      EQU     0x00000800

                AREA    STACK, NOINIT, READWRITE, ALIGN=3
Stack_Mem       SPACE   Stack_Size
                EXPORT  __initial_sp
__initial_sp

; Vector table (16 core + 32 IRQ entries)
                AREA    RESET, DATA, READONLY
                EXPORT  __Vectors
                EXPORT  __Vectors_End
                EXPORT  __Vectors_Size

__Vectors       DCD     __initial_sp            ; 0x00 initial MSP
                DCD     Reset_Handler           ; 0x04 reset entry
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
                ; IRQ 0..31: dispatched by the ROM jump table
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
