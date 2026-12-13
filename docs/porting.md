# GCC 移植说明

本工程把原厂 Keil(ARMCC)SDK 移植到 arm-none-eabi-gcc。所有适配集中放在
`config/`、`port/` 与两份链接脚本中,**尽量不改动原厂源码**。

## 1. 编译器兼容层

`config/phy62xx_gcc_compat.h` 用宏补齐 ARMCC 关键字:

| ARMCC | GCC |
| --- | --- |
| `__align(n)` | `__attribute__((aligned(n)))` |
| `__packed` | `__attribute__((packed))` |
| `__weak` | `__attribute__((weak))` |
| `__inline` | `inline` |

该头文件经 `config/phy62xx_sdk_prefix.h` 由 CMake 以 `-include` 强制包含,
因此原厂 `.c/.h` 无需改动。注意 CMake 会对重复的 `-include` 去重,
所以只能有一个前缀头。

## 2. 缺失的 CMSIS/设备头

原厂 SDK 依赖 Keil CMSIS Pack 提供的两个头文件:

| 文件 | 处理 |
| --- | --- |
| `core_cm0.h` 等 | 从 ARM CMSIS 复制到 `third_party/cmsis/include/` |
| `system_ARMCM0.h` | 在 `config/` 下提供最小实现(`SystemCoreClock`/`SystemInit` 声明) |

PHY6222 的 IRQ 编号由原厂 `components/inc/bus_dev.h` 定义;
`core_bumbee_m0.h` 会包含上述两个头,因此包含顺序必须是
`bus_dev.h` → 驱动头。

## 3. ROM 绝对符号

原厂把 BLE 栈、`clk_init()`、`drv_disable_irq()` 等放在片内 ROM。
`misc/bb_rom_sym_m0.txt` 给出 998 个 ROM 符号的地址,SYMDEFS 格式。
`port/rom_symbols.ld` 由该文件自动生成,内容形如:

```ld
PROVIDE(clk_init = 0x0001xxxx);
PROVIDE(drv_disable_irq = 0x0000a975);
```

链接时 **必须** 同时使用主链接脚本和它:

```
-Tstartup/phy6222_app.ld -Tport/rom_symbols.ld
```

> 链接器会对这些绝对符号打印
> `Forcing branch to absolute symbol in Thumb mode` 警告。
> 这是绝对符号(地址最低位置 1,表示 Thumb)的正常提示,可忽略。

## 4. 对原厂代码的改动与取舍

| 项 | 处理 | 原因 |
| --- | --- | --- |
| `driver/flash/flash.c` | 删除 `hal_cache_tag_flush()` 前的 `static`(1 行) | 头文件已声明为非 static,GCC 报错 |
| `driver/pwrmgr/pwrmgr.c` | **不参与编译**,由 `port/pwrmgr_stub.c` 提供空实现 | 其 `_section_standby_code_` 段同时放代码与数据,GCC 报 section type conflict;本工程不睡眠 |
| `driver/log/my_printf.c` | **不参与编译** | 存在 static/非 static 冲突与回调原型不一致;`DEBUG_INFO=0` 时 `LOG()` 展开为空,不需要 |
| `lib/rf.lib`、`lib/ble_host.lib` | 不链接 | ARMCC 预编译库,GCC 无法链接 |

启用低功耗(需要 pwrmgr)时:

1. 把 `pwrmgr.c` 加回 `phy62xx_drv`;
2. 将其中的 `s_pwroff_cfg` 等数据变量移出 `_section_standby_code_`
   (或改用单独段名并在链接脚本中放到 SRAM);
3. 删除 `port/pwrmgr_stub.c`,补回 `hal_pwrmgr_init()` 调用。

## 5. 新增外设驱动

以 I2C 为例:

1. 在 `CMakeLists.txt` 的 `phy62xx_drv` 中加入
   `${SDK_DIR}/components/driver/i2c/i2c.c`;
2. 在 `src/bsp/` 中新增 `bsp_i2c.c/h`,完成引脚与速率配置;
3. 应用层只调用 BSP 接口。

驱动目录已经全部加入 include 路径,无需再改头文件搜索。

## 6. 把代码放进 XIP(可选)

当前 APP 全部运行在 SRAM。若代码超过 55KB:

1. 给目标函数加 `__ATTR_SECTION_XIP__`(原厂 `types.h` 已定义);
2. 在 `startup/phy6222_app.ld` 中新增输出段,固定到
   `0x11011080 + SIZEOF(.app_image)` 之后的 Flash 地址,并设置
   `AT > ...` 使其不占 SRAM;
3. 确保 `bsp_clock_init()`(使能 SPIF 缓存)**之后**才调用这些函数。

## 7. 中断与 IAP 注意事项

- PHY6222 没有 VTOR,应用中断由 ROM 跳转表分发。原厂 UART 驱动在
  `hal_uart_init()` 中执行
  `JUMP_FUNCTION(UART0_IRQ_HANDLER) = &hal_UART0_IRQHandler`,Boot 的
  串口 IAP 依赖这条路径。若移植到 ROM 版本不同的芯片,需确认跳转表
  表项编号(`misc/jump_function.h`)与 ROM 一致。
- Boot 的 IAP 只在前台运行,不涉及中断嵌套;APP 若使用 UART 中断接收,
  同样依赖上述跳转表机制。

## 8. 验证清单

- `cmake --build build` 零错误;
- `port/`、`src/`、`boot/`、`shared/` 代码零警告(`-Wall -Wextra -Werror`);
- `build/*.map` 中 Boot ≤ 55KB SRAM、APP ≤ 55KB SRAM;
- `dist/phy6222_app.bin` 的头部与 CRC 正确
  (`python -c` 或 `mkimage.py` 输出可核对)。
