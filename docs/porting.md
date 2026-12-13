# 工程结构与移植说明(Keil)

本工程使用 **Keil MDK 5 + ARM Compiler 5(AC5)** 构建,不用 GCC/CMake。
仓库提供两个独立工程,共用同一份源码:

| 工程 | 输出 | 说明 |
| --- | --- | --- |
| `keil/phy6222_boot.uvprojx` | `dist/phy6222_boot.hex` | 校验/搬运 APP + 串口 IAP |
| `keil/phy6222_app.uvprojx`  | `dist/phy6222_app.bin/.hex` | 应用镜像(128B 头 + CRC32) |

两个工程的差异只有三处:**源码组**(boot/ vs app/)、**scatter 文件**、
**post-build 命令**;拆成两个工程是为了避免 uVision 在多 Target 工程中
合并同名源文件组。

## 1. 源码组织

| 目录 | 内容 | 是否改原厂 |
| --- | --- | --- |
| `third_party/phy62xx_sdk/` | 原厂驱动、芯片头、OSAL/BLE 头、ROM 符号表 | 否(与 SDK 3.1.1 一致) |
| `third_party/cmsis/` | ARM CMSIS Core 头文件 | 否 |
| `config/` | `system_ARMCM0.h`(设备头占位) | 自研 |
| `port/keil/` | ARMCC 启动文件 | 自研 |
| `port/pwrmgr_stub.c` | 低功耗最小实现(不睡眠) | 自研 |
| `port/rom_globals.c` | 驱动依赖的全局变量(`g_clk32K_config` 等) | 自研 |
| `port/chip_id.c` | `chip_id_one_bit_hot_convter()` 的等价实现 | 自研 |
| `shared/` | Flash 分区、镜像头、CRC32 | 自研 |
| `boot/` | Boot 逻辑 | 自研 |
| `src/bsp/` | 板级支持包 | 自研 |
| `src/app/` | 应用示例 | 自研 |

### 未参与编译的原厂文件

| 文件 | 原因 |
| --- | --- |
| `driver/pwrmgr/pwrmgr.c` | 本工程不进入睡眠,由 `port/pwrmgr_stub.c` 提供空实现 |
| `driver/log/my_printf.c` | `DEBUG_INFO=0`,日志宏展开为空,不需要 |
| `lib/ble_host.lib` | 未启用 BLE;需要时按第 5 节加入 |

`flash.c` 用到的 `chip_id_one_bit_hot_convter()` 原实现在 `lib/rf.lib` 中;
为了不让 Boot 链接整个 RF 库,本工程在 `port/chip_id.c` 里按 `rf.lib`
`patch.o` 的机器码做了等价实现。**当前两个工程都不链接 rf.lib。**
启用 BLE 时再按第 5 节加入 `rf.lib`、`ble_host.lib`。

## 2. 分散加载(Scatter)

`keil/phy6222_boot.sct`:

```
LR_BOOT   0x1FFF1838 0x0000DBC8   ; 主体(向量表 + 代码 + 数据 + ZI)
LR_LOADER 0x1FFFF400 0x00000400   ; Boot 搬运/跳转代码
LR_STACK  0x1FFFF800 0x00000800   ; 栈(UNINIT,不占镜像)
```

`keil/phy6222_app.sct`:

```
LR_APP    0x1FFF1838 0x0000DBC8   ; APP 全部内容(加载地址 = 运行地址)
LR_STACK  0x1FFFF800 0x00000800   ; 栈
```

要点:

1. **`*.o (RESET, +First)`** 保证向量表在 0x1FFF1838;
2. **加载地址 = 运行地址**:镜像直接描述 SRAM 布局,下载工具负责落到
   Flash 并生成 `0x11002000` 的 ROM 引导信息;
3. **栈放在 0x1FFFF800**:Boot 把 APP 搬到 0x1FFF1838 时,低地址会被覆盖,
   栈必须在这之外;
4. `+ZI` 的段不占镜像空间,由 C 库 `__main` 清零。

## 3. ROM 符号

BLE 协议栈、`clk_init()`、`drv_disable_irq()` 等实现在片内 ROM。
工程通过 **Options → Linker → Misc controls** 传入原厂符号表:

```
..\third_party\phy62xx_sdk\misc\bb_rom_sym_m0.txt
```

若链接报 `L6218E: Undefined symbol clk_init / drv_disable_irq`,
先检查这一行是否还在(路径相对 `.uvprojx` 所在目录)。

## 4. 新增外设驱动

以 I2C 为例:

1. 把 `third_party/phy62xx_sdk/components/driver/i2c/i2c.c` 加到
   `driver` 组;
2. Include Paths 已包含全部 20 个驱动目录,无需再改;
3. 在 `src/bsp/` 增加 `bsp_i2c.c/h`,应用层只调 BSP。

若新驱动引用 OSAL/定时器等,还需要把对应原厂源文件加入工程,
并确认 ROM 符号表覆盖其依赖。

## 5. 启用 BLE

1. Linker → Misc 保留 `bb_rom_sym_m0.txt`;
2. 在工程中加入 `lib/rf.lib`、`lib/ble_host.lib`(作为文件加入组);
3. 加入 `misc/jump_table.c`;
4. 参考原厂 `example/ble_peripheral/simpleBlePeripheral`,把 GAP/GATT
   及 profile 源文件加入 `app` 组;
5. App 体积会变大,注意 `ER_APP` 不超过 0x1FFF1838~0x1FFFF400(55KB)。

## 6. 启用低功耗

1. 把 `driver/pwrmgr/pwrmgr.c` 加入 `driver` 组;
2. 从工程移除 `port/pwrmgr_stub.c`,避免符号重复;
3. 在 `main()` 里按原厂例程调用 `hal_pwrmgr_init()`;
4. 确认 `_section_standby_code_` 段在 scatter 中未被错误放置。

## 7. 验证清单

1. 两个 Target 编译链接零错误、零警告;
2. `.map` 中 ER_BOOT/ER_APP ≤ 55KB,loader ≤ 1KB,ER_STACK 正好 2KB;
3. `dist/phy6222_app.bin` 前 32 字节头部合法,CRC32 与载荷一致;
4. `dist/phy6222_boot.hex` 中包含 0x1FFF1838 与 0x1FFFF400 两段。
