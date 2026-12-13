# Keil(MDK)工程说明

仓库提供**两个独立的 Keil 工程**,而不是一个工程里的两个 Target:

| 工程 | 产物 | 说明 |
| --- | --- | --- |
| `phy6222_boot.uvprojx` | `dist/phy6222_boot.hex` | 引导 + 串口 IAP |
| `phy6222_app.uvprojx`  | `dist/phy6222_app.bin/.hex` | 应用镜像(128B 头 + CRC32) |

> **为什么要拆成两个工程**:uVision 在保存多 Target 工程时,会把同名
> 源文件组在各 Target 间合并。本仓库的 Boot/App 只有部分源文件不同,
> 拆开后可以彻底避免"Boot 里混入 `src/main.c`、`main` 符号重复定义"的问题。
> 两个工程共用同一份源码,只是源码组与 scatter 不同。

## 1. 环境要求

- **Keil MDK 5**
- **ARM Compiler 5(AC5)** —— 原厂 SDK 的 `__align` 等关键字 AC6 不支持,
  请在 `Options for Target → Target → ARM Compiler` 选择 v5;
- **ARM.CMSIS Pack**(工程设备为 `ARMCM0`);
- **Python 3**(App 的 post-build 需要,用于加镜像头);
- 原厂下载工具(PhyPlusKit / phyburner),用于烧录 Boot。

## 2. 打开与编译

### Boot

1. 打开 `keil/phy6222_boot.uvprojx`;
2. `Project → Build Target`(F7);
3. 产物:`keil/Objects/Boot/phy6222_boot.axf` → `dist/phy6222_boot.hex`。

### App

1. 打开 `keil/phy6222_app.uvprojx`;
2. `Project → Build Target`(F7);
3. 产物:`keil/Objects/App/phy6222_app.axf` → `dist/phy6222_app.bin/.hex`。

App 的 post-build 依次执行:

```
fromelf.exe --bin --output ".\Objects\App\phy6222_app_raw.bin" ".\Objects\App\phy6222_app.axf"
python "..\tools\mkimage.py" --raw ".\Objects\App\phy6222_app_raw.bin" --out "..\dist\phy6222_app.bin" --hex "..\dist\phy6222_app.hex"
```

> 若系统里 Python 命令不是 `python`,请在
> `Options for Target → User → After Build` 中改成 `py` 或 `python3`。
> 两个工程都有 Before-Build 步骤自动创建 `dist/` 目录。

## 3. 源码组

两个工程的结构相同,只有 `boot` / `app` 组不同:

| 组 | Boot | App |
| --- | --- | --- |
| `startup` | `port/keil/startup_phy6222.s` | 同左 |
| `boot` | `boot/main.c`、`boot_image.c`、`boot_iap.c` | — |
| `app` | — | `src/main.c`、`src/app/app_demo.c` |
| `bsp` | `src/bsp/*.c` | 同左 |
| `shared` | `shared/crc32.c`、`port/pwrmgr_stub.c`、`port/rom_globals.c`、`port/chip_id.c` | 同左 |
| `driver` | gpio/uart/clock/flash/timer/watchdog | 同左 |

Include Paths 包含全部 20 个原厂驱动目录(驱动之间会互相包含
`pwrmgr.h`、`log.h` 等)。

## 4. 烧录

- **Boot**:用原厂下载工具烧 `dist/phy6222_boot.hex`。
  Keil 自带的 Flash Download **不能**代替:ROM 需要下载工具生成的
  `0x11002000` 引导信息。
- **App**:通过 Boot 的串口 IAP(`tools/iap_host.py`),或用下载工具烧
  `dist/phy6222_app.hex`(地址 `0x11011000`)。

## 5. 常见问题

| 现象 | 处理 |
| --- | --- |
| `Target uses ARM-Compiler 'Default Compiler Version 5' which is not available` | 安装 **Arm Compiler 5**(MDK 5.37 起需单独安装 Legacy Support) |
| `Device 'ARMCM0' not found` | 安装 ARM.CMSIS Pack,或 Options→Device 手动选 Cortex-M0 |
| `cannot open source input file "xxx.h"` | Include Paths 必须含 `..\third_party\cmsis\include` 与全部 `components\driver\<外设>` 目录 |
| `L6218E: Undefined symbol clk_init / drv_disable_irq` | Linker→Misc 中必须有 `..\third_party\phy62xx_sdk\misc\bb_rom_sym_m0.txt` |
| `Cannot place section ... boot_loader_area` | 确认 Boot 工程编译了 `boot/boot_image.c`,且 `.sct` 含 `* (boot_loader_area)` |
| `Symbol main multiply defined` | 说明打开的是旧的合并工程;请用本目录下两个独立 `.uvprojx` |
| `fromelf.exe` / `python` 相关 | 只是 post-build 失败;先看 `.axf` 是否已生成,再修 PATH |
| `A1159E` / `A1311E` 汇编错误 | 汇编/scatter 注释已 ASCII 化,若自行添加注释请保持英文 |

> 更新工程或首次编译前,建议删除 `keil/Objects/`、`keil/Listings/`
> 和 `keil/*.uvoptx`,避免复用旧的组/对象缓存。

## 6. 后续接 BLE

1. Linker → Misc 保留 `bb_rom_sym_m0.txt`;
2. 在工程中加入 `third_party/phy62xx_sdk/lib/rf.lib`、`ble_host.lib`
   (作为文件加入组);
3. 加入 `third_party/phy62xx_sdk/misc/jump_table.c`;
4. 参考原厂 `example/ble_peripheral/simpleBlePeripheral` 增加 GAP/GATT
   与 profile 源文件;
5. App 体积会变大,注意 ER_APP 不超过 0x1FFF1838~0x1FFFF400(55KB)。

## 7. 验证状态

> 工程基于原厂 `gpio.uvprojx` 模板生成;全部源码已在 ARM Compiler 5
> (V5.06u7)下**编译通过**,scatter 已按 armlink 语法修正。
> 首次 Build 后请确认两个工程均生成 `.axf` 与 `dist/` 产物。
