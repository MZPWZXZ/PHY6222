# 架构说明

## 1. 分层

```
应用层  src/app/            app_demo.c —— 只调用 BSP,不直接碰寄存器
─────────────────────────────────────────────────────────────
BSP 层  src/bsp/            board.h(引脚) + bsp_clock/uart/led/delay
─────────────────────────────────────────────────────────────
驱动层  third_party/        原厂 components/driver(gpio/uart/clock/flash/...)
─────────────────────────────────────────────────────────────
硬件    PHY6222              Cortex-M0 + ROM(BLE 栈/跳转表) + SPIF Flash
```

依赖方向严格单向:`app → bsp → driver → 寄存器`。
应用代码不得 `#include "gpio.h"` 之类的驱动头,引脚与板级差异只能出现在
`src/bsp/`。

### 为什么要 BSP

原厂驱动是"芯片级"的:引脚、UART 实例、时钟选择都是调用参数。
BSP 把这些参数固化成 `board.h` 中的板级定义,并提供语义化接口
(`bsp_led_set()`、`bsp_uart_puts()`),使应用与硬件解耦。

## 2. 启动流程

```
上电
 │
 ├─ 片内 ROM:读 Flash 0x11002000 引导信息
 │     把 Boot 的 SRAM 段搬到 0x1FFF1838
 │     跳转到 [0x1FFF1838+4](复位入口)
 │
 ├─ Boot(main.c)
 │     1. bsp_clock_init():clk_init() + SPIF 缓存使能
 │     2. UART 初始化,打印版本
 │     3. boot_image_check():校验 APP 头部 + CRC32
 │     4. 有效 → 300ms 内等 'U'
 │          未收到 → boot_image_boot():搬运 + 跳转
 │          收到   → 进入 IAP
 │     5. 无效/升级完成 → boot_iap_run() → 再跳转
 │
 └─ APP(src/main.c)
        bsp_clock_init() → bsp_uart_init() → bsp_led_init() → app_demo_run()
```

### 关键设计点

1. **镜像运行在 SRAM**
   PHY6222 的 ROM 引导流程就是"把 Flash 中的 SRAM 段搬到 0x1FFF1838"。
   本工程沿用该模型:ELF 的 VMA/LMA 都是 SRAM 地址,下载工具负责落盘与
   引导信息。这样不需要 XIP 缓存初始化即可运行,也符合原厂示例。

2. **Boot 与 APP 共用 0x1FFF1838**
   Boot 先把 APP 映像 memcpy 到 0x1FFF1838,再跳转。为避免"自己覆盖自己",
   搬运与跳转代码必须放在 APP 映像之外:链接脚本把
   `.boot_loader_area` 固定在 `0x1FFFF400`(原厂 slboot 也使用该地址)。
   该函数只使用寄存器、不访问任何全局变量。

3. **不使用 VTOR**
   PHY6222(Cortex-M0)的异常向量固定在 ROM;应用的中断通过 ROM 跳转表
   (0x1FFF0000,共 32 项)分发。原厂驱动通过 `JUMP_FUNCTION(x) = handler`
   注册 ISR,例如 UART0 对应表项 `V11_IRQ_HANDLER`。
   因此启动文件**不写 VTOR**,向量表仅作为镜像入口记录(SP + 复位入口)。

4. **APP 镜像格式**
   见 `shared/image.h`:

   ```
   0x11011000  128B 头部(magic/version/sram_run/sram_lma/sram_size/
                        image_size/crc32/build_id)
   0x11011080  SRAM 段的逐字节映像(链接地址 0x1FFF1838)
   ```

   Boot 校验头部与整个载荷的 CRC32,然后把 `sram_size` 字节搬到
   `sram_run`;`.bss` 由 APP 启动代码清零。

## 3. 构建目标

| 目标 | 链接脚本 | 说明 |
| --- | --- | --- |
| `phy6222_boot.elf` | `startup/phy6222_boot.ld` | .boot_image + .boot_loader |
| `phy6222_app.elf`  | `startup/phy6222_app.ld`  | 单块 SRAM 映像 |

Boot 只链接 BSP + 驱动中必要的部分;APP 额外链接应用层。
`gc-sections` 保证未使用的驱动函数不会进入镜像。

## 4. 为什么 APP 不做 XIP

- 本工程 APP 约 7.5KB,SRAM 可用 55KB,空间充裕;
- XIP 需要在 `main()` 早期使能 SPIF 缓存,且 FLASH 擦写期间不能执行,
  增加约束;
- 需要更大代码空间时,可按 `docs/porting.md` 的说明把只读代码放入
  `_section_xip_code_` 段并在 `bsp_clock_init()` 之后再调用。

## 5. 中断与临界区

- 原厂驱动使用 `HAL_ENTER_CRITICAL_SECTION()`(映射到 ROM 的
  `drv_disable_irq()/drv_enable_irq()`),本工程直接沿用;
- ROM 符号通过 `port/rom_symbols.ld` 以绝对地址 `PROVIDE` 引入,
  由 `third_party/phy62xx_sdk/misc/bb_rom_sym_m0.txt` 自动生成。
