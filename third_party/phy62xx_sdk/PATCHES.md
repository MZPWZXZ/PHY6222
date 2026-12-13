# 原厂 SDK 修改记录

`third_party/phy62xx_sdk/` 来自 PhyPlus **PHY62XX SDK 3.1.1**。

**本仓库未修改任何原厂源码。** 与官方 SDK 相比只有"裁剪"和"选择编译":

## 1. 裁剪

未包含 `example/`、`components/ethermind/`、`components/profiles/`、
`lib/` 之外的大型二进制等与本工程无关的内容。

## 2. 未参与编译的原厂文件

| 文件 | 原因 |
| --- | --- |
| `components/driver/pwrmgr/pwrmgr.c` | 本工程不进入睡眠,由 `port/pwrmgr_stub.c` 提供空实现 |
| `components/driver/log/my_printf.c` | `DEBUG_INFO=0` 时日志宏展开为空,不需要 |
| `lib/rf.lib`、`lib/ble_host.lib` | 当前未启用 BLE;需要时在 Keil 工程中加入 |

## 3. 编译配置

原厂源码需要的宏(`PHY_MCU_TYPE`、`CFG_SLEEP_MODE`、`DEBUG_INFO`)
通过 `keil/phy6222.uvprojx` 的 `Define` 传入,ROM 绝对符号通过
Linker Misc 的 `misc/bb_rom_sym_m0.txt` 引入,均未改动源码。
