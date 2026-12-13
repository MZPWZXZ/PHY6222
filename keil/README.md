# Keil(MDK)工程说明

`keil/phy6222.uvprojx` 是本仓库唯一的构建工程,包含两个 Target:

| Target | 产物 | 说明 |
| --- | --- | --- |
| `Boot` | `Objects/Boot/phy6222_boot.axf` → `dist/phy6222_boot.hex` | 引导 + 串口 IAP |
| `App`  | `Objects/App/phy6222_app.axf` → `dist/phy6222_app.bin/.hex` | 应用镜像(带 128B 头 + CRC32) |

两个 Target 共用同一套源码,只有链接脚本与源文件组合不同。

## 1. 环境要求

- **Keil MDK 5**
- **ARM Compiler 5(AC5)** —— 原厂 SDK 的 `__align` 等关键字 AC6 不支持,
  请在 `Options for Target → Target → ARM Compiler` 选择 *Use default
  compiler version 5*;
- **ARM.CMSIS Pack 4.2.0 或更高**(工程设备为 `ARMCM0`);
- **Python 3**(App 的 post-build 需要,用于加镜像头);
- 原厂下载工具(PhyPlusKit / phyburner),用于烧录 Boot。

## 2. 打开与编译

1. 打开 `keil/phy6222.uvprojx`;
2. 工具栏选择 Target:`Boot` 或 `App`;
3. `Project → Build Target`(F7);
4. 产物:
   - `keil/Objects/Boot/*`、`keil/Objects/App/*`(`.axf`、`.hex`);
   - `dist/phy6222_boot.hex`(Boot);
   - `dist/phy6222_app.bin` / `dist/phy6222_app.hex`(App)。

> **更新工程或首次编译前**,建议删除 `keil/Objects/`、`keil/Listings/`
> 和 `keil/phy6222.uvoptx`(uVision 的用户选项缓存),再重新打开工程。
> 旧的 `.o`/`.uvoptx` 会让 uVision 复用过期配置,表现为同一文件被编译两次、
> 对象被改名成 `xxx_1.o`。

App 的 post-build 依次执行:

```
fromelf.exe --bin --output ".\Objects\App\phy6222_app_raw.bin" ".\Objects\App\phy6222_app.axf"
python "..\tools\mkimage.py" --raw ".\Objects\App\phy6222_app_raw.bin" --out "..\dist\phy6222_app.bin" --hex "..\dist\phy6222_app.hex"
```

> 若系统里 Python 命令不是 `python`,请在
> `Options for Target → User → After Build` 中改成 `py` 或 `python3`。

## 3. 烧录

- **Boot**:用原厂下载工具烧 `dist/phy6222_boot.hex`。
  Keil 自带的 Flash Download **不能**代替:ROM 需要下载工具生成的
  `0x11002000` 引导信息。
- **App**:通过 Boot 的串口 IAP(`tools/iap_host.py`),或用下载工具烧
  `dist/phy6222_app.hex`(地址 `0x11011000`)。

## 4. 常见问题

| 现象 | 处理 |
| --- | --- |
| `Target uses ARM-Compiler 'Default Compiler Version 5' which is not available` | 安装 **Arm Compiler 5**(MDK 5.37 起需单独安装 Legacy Support),或在 Options→Target 手动选已安装的 v5 |
| `Device 'ARMCM0' not found` | 安装 ARM.CMSIS Pack,或在 Options→Device 手动选 Cortex-M0 |
| `error: #5: cannot open source input file "xxx.h"` | Include Paths 必须包含 `..\third_party\cmsis\include` 以及 **全部** `components\driver\<外设>` 目录(驱动会互相包含 `pwrmgr.h`、`log.h` 等) |
| `L6218E: Undefined symbol clk_init / drv_disable_irq` | ROM 符号表没生效:确认 Linker→Misc 中为 `--symdefs=..\third_party\phy62xx_sdk\misc\bb_rom_sym_m0.txt`,且路径相对工程目录存在 |
| 链接报 `boot_loader_area` 未放置 | 确认 `boot/boot_image.c` 参与 Boot 编译,且 `phy6222_boot.sct` 含 `* (boot_loader_area)` |
| `A1159E: Non-ASCII character` 之类的汇编错误 | `port/keil/startup_phy6222.s` 与 `keil/*.sct` 的注释已改为纯 ASCII,若自行添加注释请保持英文 |
| `fromelf.exe` 找不到 | 将 MDK 的 `ARM\ARMCC\bin` 加入 PATH,或在 After Build 用绝对路径 |
| App 编译后 `dist` 没有文件 | 检查 Python 是否可用、`dist` 目录是否可写 |

## 5. 后续接 BLE

Keil 工程已经预留了原厂 SDK 的 include 路径与 ROM 符号配置。接 BLE 时:

1. 在 `Linker → Misc` 保留 `misc/bb_rom_sym_m0.txt`;
2. 加入原厂库 `third_party/phy62xx_sdk/lib/rf.lib`、`ble_host.lib`
   (Options → Linker → Libraries);
3. 加入 `misc/jump_table.c` 到工程;
4. 参考原厂 `example/ble_peripheral/simpleBlePeripheral` 增加 GAP/GATT
   源文件与 profile;
5. 注意 Boot 与 App 的镜像头/CRC 逻辑不受 BLE 影响,但 App 体积会变大,
   需重新确认不超过 55KB SRAM 上限。

## 6. 验证状态

> 工程基于原厂 `gpio.uvprojx` 模板生成;全部源码已在 ARM Compiler 5
> (V5.06u7)下**编译通过**,链接脚本已按 armlink 语法修正,
> 首次 Rebuild 后请确认两个 Target 均生成 `.axf` 与 `dist/` 产物。
