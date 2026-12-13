# AGENTS.md — 仓库工作准则

本文件面向后续参与本仓库开发的人类协作者与 AI 智能体(Agent),
是**必须遵守**的工作纪律。开发前请先完整阅读本文档、
`docs/architecture.md` 与 `CHANGELOG.md`。

## 1. 项目简介

- 目标芯片:**PHY6222**(奉加微 Phyplus,ARM Cortex-M0);
  96KB ROM(BLE 协议栈/跳转表)、64KB SRAM、512KB Flash。
- 架构:**Boot + APP 双镜像**,均运行在 SRAM,由 ROM/下载工具装载。
- 工具链:**Keil MDK 5 + ARM Compiler 5(AC5)**,不使用 GCC/CMake。
- 驱动来源:**原厂 PHY62XX SDK 3.1.1**,裁剪后放在
  `third_party/phy62xx_sdk/`,保持原样、不做修改。

## 2. 分层规则(硬性)

```
src/app/  →  src/bsp/  →  third_party/phy62xx_sdk/components/driver/
```

1. 应用层**禁止**直接包含驱动头(`gpio.h`、`uart.h` 等),
   只能包含 `src/bsp/*.h`;
2. 板级差异(引脚、波特率、LED 极性)只允许出现在 `src/bsp/board.h`
   与 `bsp_*.c`;
3. `boot/` 可以使用 BSP,但**不得**依赖 `src/app/`;
4. `shared/` 只放 Boot 与 APP 都需要的纯数据/算法(镜像头、CRC),
   不得引用驱动;
5. `port/` 只放编译器适配(启动文件、低功耗桩),不得放业务逻辑。

## 3. 构建与验证

```
Keil MDK 5 打开 keil/phy6222_boot.uvprojx → Build → dist/phy6222_boot.hex
Keil MDK 5 打开 keil/phy6222_app.uvprojx  → Build → dist/phy6222_app.bin/.hex
```

要求:ARM Compiler 5、ARM.CMSIS Pack、Python 3(App 的 post-build)。

**"测试通过"的定义**(开发期无硬件,以编译级验证为准):

1. 两个工程(Boot / App)编译链接零错误、零警告;
2. `keil/Objects/Boot/phy6222_boot.map`、`keil/Objects/App/phy6222_app.map`
   中 SRAM 占用 ≤ 55KB(0x1FFF1838~0x1FFFF400),
   `.boot_loader` ≤ 1KB,`.sct` 的 `ER_STACK` 未被占用;
3. `dist/phy6222_app.bin` 头部字段正确、CRC32 与载荷匹配
   (可用 Python 读取前 32 字节核对);
4. 若改动了内存布局,检查 `dist/phy6222_boot.hex` 中确实包含 0x1FFF 段。

> 更新工程后必须先删除 `keil/Objects/`、`keil/Listings/`、
> `keil/*.uvoptx`,否则 uVision 会复用旧的组/对象缓存。

## 4. 修改纪律

1. 每次修改前:`git status` + 阅读 `CHANGELOG.md` 最新条目;
2. 任何代码/配置/文档改动,先向 `CHANGELOG.md` 追加一条
   (`### yyyy-mm-dd 序号 简述`,写明改动文件与原因);
3. 修改后必须重新编译验证通过才能提交;
4. 提交信息使用 Conventional Commits(`feat:`/`fix:`/`docs:`/
   `build:`/`chore:`/`refactor:`/`test:`),正文写明验证结果;
5. 一次提交只包含一个逻辑变更。

## 5. third_party 纪律(只读)

- `third_party/phy62xx_sdk/**` 与官方 SDK 3.1.1 一致,**禁止修改**;
- `third_party/cmsis/`:ARM CMSIS 头文件,禁止修改;
- 新增第三方代码必须先登记到 `THIRD_PARTY_NOTICES.md`;
- 需要适配时,优先在 `config/`、`port/` 增加包装层,
  而不是改动原厂源码。

## 6. 编码规范

1. UTF-8(无 BOM)、LF 换行,由 `.gitattributes` 保证;
2. Linux 风格:4 空格缩进,函数左大括号独占一行,
   `if/for/while` 左大括号同行;行宽尽量 ≤ 100 列;
3. 标识符 snake_case;宏全大写;
4. 每个 `.c/.h` 文件头写 `\file` 说明,函数前写
   `\brief/\param/\return`(无参数写 `\param None`);
5. 不使用动态内存;中断上下文不得调用阻塞接口
   (Boot 的 IAP 只在前台运行,除外);
6. 汇编与 scatter 文件只使用 ASCII 注释(armasm/armlink 对非 ASCII
   支持不稳定)。

## 7. 常见坑(务必牢记)

- **没有 VTOR**:不要写 `SCB->VTOR`,中断由 ROM 跳转表分发;
- **跳转表在 0x1FFF0000**:镜像从 0x1FFF1838 开始,两者不能重叠;
- **Boot 搬运代码必须放在 0x1FFFF400**:APP 映像会覆盖低地址 SRAM;
- **栈必须放在 0x1FFFF800**:否则 Boot 搬运 APP 时会覆盖自己的栈;
- **Flash 擦写期间不能执行 Flash 中的代码**:Boot 全部运行在 SRAM;
- **SPIF 缓存**:`clk_init()` + `hal_spif_cache_init()` 之前不要访问
  0x11000000 处的 XIP 代码;
- **镜像头与 scatter 必须同步**:改 `keil/*.sct` 的分区常量时,
  同步改 `shared/flash_map.h`、`shared/image.h`、`tools/mkimage.py`;
- **原厂 `my_printf.c`/`pwrmgr.c` 当前不参与编译**,不要误以为可用;
- 串口 IAP 的 CRC 是 CRC32(IEEE),不是原厂 boot sector 的 CRC16。
