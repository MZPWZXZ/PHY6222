# PHY6222 固件工程

基于**原厂 PHY62XX SDK 3.1.1** 的 PHY6222(ARM Cortex-M0 BLE SoC)固件框架,
按 **原厂驱动 → BSP → APP** 分层,并把 **Boot** 与 **APP** 拆成两个独立镜像。
构建系统为 CMake + arm-none-eabi-gcc,不使用 Keil 工程文件。

```
┌──────────────────────────────┐
│ APP 层    src/app/           │  业务逻辑,只依赖 BSP
├──────────────────────────────┤
│ BSP 层    src/bsp/           │  board.h 引脚映射 + 板级封装
├──────────────────────────────┤
│ 驱动层    third_party/       │  原厂 components/driver(尽量零改动)
│           phy62xx_sdk/       │
└──────────────────────────────┘
        ▲                    ▲
        │ 共享                │ 独立镜像
   shared/ 镜像头/CRC     boot/ 引导 + 串口 IAP
```

## 1. 特性

- **原厂驱动原样保留**:`third_party/phy62xx_sdk/components/driver/**` 与官方
  SDK 3.1.1 一致(仅 `flash.c` 一处 GCC 兼容性改动,见
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md));
- **Boot/APP 分离**:两个独立 ELF/HEX,Boot 负责镜像校验、搬运、串口升级;
- **镜像格式带校验**:128 字节镜像头 + CRC32,损坏的 APP 不会被启动;
- **可移植的板级层**:换板只改 `src/bsp/board.h` 与 `bsp_*.c`;
- **纯 GCC 工具链**:CMake + `arm-none-eabi-gcc`,Windows 一键 `build.bat`。

## 2. 目录结构

```
├── CMakeLists.txt            顶层构建(两个镜像)
├── build.bat                 Windows 一键构建
├── cmake/                    交叉编译工具链文件
├── config/                   原厂宏配置 + ARMCC→GCC 兼容前缀头
├── shared/                   flash_map.h、image.h、CRC32(Boot/APP 共享)
├── port/                     GCC 适配层(启动文件、ROM 符号、libc 桩)
├── startup/                  Boot/APP 两份链接脚本
├── boot/                     Boot 镜像源码(校验、搬运、串口 IAP)
├── src/                      APP 镜像源码
│   ├── main.c
│   ├── app/                  应用层示例
│   └── bsp/                  板级支持包
├── keil/                     Keil 工程(.uvprojx)与两份 scatter 文件
│   ├── phy6222.uvprojx       Boot / App 两个 Target
│   ├── phy6222_boot.sct
│   └── phy6222_app.sct
├── port/keil/                Keil(ARMCC)启动文件
├── tools/                    mkimage.py(镜像打包)、iap_host.py(升级上位机)
├── docs/                     架构、IAP 协议、移植说明
├── third_party/
│   ├── cmsis/                ARM CMSIS Core(Cortex-M0)
│   └── phy62xx_sdk/          原厂 PHY62XX SDK 3.1.1 裁剪
└── dist/                     构建产物(不入库)
```

## 3. 快速开始

本工程提供**两种构建方式**,源码与内存布局完全一致:

### 3.1 Keil(主推,后续接 BLE 也走这条路)

用 Keil MDK 5 打开 [keil/phy6222.uvprojx](keil/phy6222.uvprojx),
切换 Target `Boot` / `App` 后 F7 编译。要求 **ARM Compiler 5**、ARM.CMSIS
Pack 和 Python 3;细节与常见问题见 [keil/README.md](keil/README.md)。

### 3.2 GCC(命令行 / CI)

前置:CMake ≥ 3.20、arm-none-eabi-gcc、Python 3(镜像打包)。

```powershell
# Windows
.\build.bat

# 通用
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi-gcc.cmake -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

两种方式产物路径相同:

产物:

| 文件 | 用途 |
| --- | --- |
| `dist/phy6222_boot.hex` | Boot 镜像,**用原厂下载工具**烧录 |
| `dist/phy6222_app.bin`  | APP 完整镜像(镜像头 + SRAM 段),用于串口 IAP |
| `dist/phy6222_app.hex`  | 同上,Intel HEX(0x11011000 起),可用下载工具直接烧 APP 分区 |

> Keil 的 Flash Download 不能代替原厂下载工具(ROM 引导信息由工具生成)。

## 4. 烧录与升级

### 4.1 首次烧录 Boot

Boot 的运行地址在 SRAM,下载工具需要把 SRAM 段落到 Flash 并在
`0x11002000` 生成 ROM 引导信息。**这一步必须使用原厂下载工具**
(PhyPlusKit / phyburner 等),直接烧 `.hex` 即可,工具会自动处理引导信息。

### 4.2 升级 APP(串口 IAP)

```powershell
pip install pyserial
python tools/iap_host.py -p COM11 dist/phy6222_app.bin
```

- 上电后 300ms 内发送 `U` 进入升级模式;
- APP 无效(空白/校验失败)时 Boot 会自动停在升级模式;
- 协议见 [docs/iap_protocol.md](docs/iap_protocol.md)。

### 4.3 直接烧录 APP

用下载工具把 `dist/phy6222_app.hex` 烧到 `0x11011000` 即可;
APP 仍然由 Boot 校验后启动。

## 5. 内存布局

| 地址 | 大小 | 用途 |
| --- | --- | --- |
| `0x11000000` | 8KB | ROM 保留 |
| `0x11002000` | 4KB | ROM 引导信息(下载工具生成) |
| `0x11003000` | 4KB | 二级引导信息(原厂 OTA 使用) |
| `0x11004000` | — | RF 校准字等厂商保留 |
| `0x11011000` | 60KB | **APP 分区**(镜像头 + SRAM 段) |
| `0x11020000` | 余下 | NVM / 用户数据 |
| `0x1FFF0000` | 1KB | ROM 跳转表 |
| `0x1FFF0400` | 1KB | 全局配置区 |
| `0x1FFF1838` | ≤55KB | 镜像运行区(向量表) |
| `0x1FFFF400` | 1KB | Boot 搬运代码 |
| `0x20000000` | — | 栈顶 |

> Boot 自身的 SRAM 段由下载工具决定落盘位置(通常位于低地址),
> 不假设固定地址;APP 分区固定 `0x11011000`。

## 6. 板级默认引脚

| 功能 | 引脚 | 配置位置 |
| --- | --- | --- |
| 调试串口 TX | `P09` | `src/bsp/board.h` |
| 调试串口 RX | `P10` | 同上 |
| 指示灯 | `P11`(高电平点亮) | 同上 |
| 用户按键 | `P14`(预留,示例未使用) | 同上 |

换板时只需修改 `board.h` 与对应的 `bsp_*.c`;引脚定义来自原厂例程的
常见接法,请以实际原理图为准。

## 7. 已知限制

- **BLE 协议栈未集成**:原厂 `lib/rf.lib`、`lib/ble_host.lib` 为 ARMCC 预编译库。
  GCC 构建无法链接;Keil 工程已预留库位置,按
  [keil/README.md](keil/README.md) 第 6 节加入 `rf.lib`/`ble_host.lib`/
  `jump_table.c` 即可开始 BLE 开发。原厂 BLE 头文件已保留在 `third_party/`。
- **低功耗未启用**:`port/pwrmgr_stub.c` 提供"不睡眠"的最小实现;
  启用原厂 `pwrmgr.c` 需处理其 GCC 段冲突,见
  [docs/porting.md](docs/porting.md)。
- **无 RTOS**:示例为前后台程序。

## 8. 文档

- [docs/architecture.md](docs/architecture.md):分层与启动流程
- [docs/iap_protocol.md](docs/iap_protocol.md):串口升级协议
- [docs/porting.md](docs/porting.md):GCC 移植说明与已知差异
- [AGENTS.md](AGENTS.md):仓库开发纪律

## 9. 许可

原厂 SDK 代码版权归奉加微(Phyplus)所有,使用须遵守其 SDK 许可;
ARM CMSIS 头文件遵循 Apache-2.0。详见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。
