# THIRD_PARTY_NOTICES

本仓库包含以下第三方代码,版权归各自所有者。

## 1. Phyplus PHY62XX SDK 3.1.1

- 来源:奉加微电子(上海)有限公司官方 SDK
  `phy62xx_sdk_3.1.1.zip`
  (https://www.phyplusinc.com/support/5.html)
- 位置:`third_party/phy62xx_sdk/`
- 许可:原厂 SDK 许可(Phyplus confidential and proprietary)。
  仅允许在 Phyplus BLE 芯片产品中使用;不得单独再分发或用于其他芯片。
  使用前请确认你已获得原厂授权。
- 本仓库保留的内容:
  - `components/driver/**`:全部外设驱动源码(原样保留);
  - `components/inc/**`、`components/arch/**`:芯片寄存器与内核头;
  - `components/osal/**`、`components/ble/**`、`components/libraries/crc16`:
    OSAL/BLE 头文件(为后续扩展保留);
  - `misc/**`:跳转表、ROM 符号表等;
- `lib/*.lib`:原厂 ARMCC 预编译库,**当前未链接**。
  其中 `rf.lib` 的 `chip_id_one_bit_hot_convter()` 已在
  `port/chip_id.c` 中做等价实现,避免 Boot 引入 RF/协议栈代码。
- 裁剪说明:未包含 `example/`、`components/ethermind/`、`components/profiles/`
  等与本工程无关的大体积内容。

### 修改情况

`third_party/phy62xx_sdk/**` 与官方 SDK 3.1.1 **完全一致,未做任何修改**。
本工程只通过 Keil 工程的宏定义、include 路径和链接选项进行配置。

## 2. ARM CMSIS Core(Cortex-M0)

- 位置:`third_party/cmsis/include/`
- 文件:`core_cm0.h`、`core_cmFunc.h`、`core_cmInstr.h`
- 来源:ARM CMSIS 5(Cortex-M0 内核头文件),随 arm-none-eabi 工具链/
  Keil CMSIS Pack 分发。
- 许可:Apache License 2.0。

## 3. 说明

`keil/`、`port/`、`src/`、`boot/`、`shared/`、`tools/` 下的工程文件、
启动文件、BSP 与应用代码为本工程原创(除非另有说明),可自由修改。
