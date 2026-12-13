# AGENTS.md — 仓库工作准则

本文件面向后续参与本仓库开发的人类协作者与 AI 智能体(Agent),
是**必须遵守**的工作纪律。开发前请先完整阅读本文档、
`docs/architecture.md` 与 `CHANGELOG.md`。

## 1. 项目简介

- 目标芯片:**PHY6222**(奉加微 Phyplus,ARM Cortex-M0);
  96KB ROM(BLE 协议栈/跳转表)、64KB SRAM、512KB Flash。
- 架构:**Boot + APP 双镜像**,均运行在 SRAM,由 ROM/下载工具装载。
- 工具链:**Keil MDK(ARM Compiler 5)为主**,同时保留
  GCC(arm-none-eabi)+ CMake 构建,便于 CI/无 Keil 环境验证。
  两套构建共用同一份源码与同一内存布局。
- 驱动来源:**原厂 PHY62XX SDK 3.1.1**,裁剪后放在
  `third_party/phy62xx_sdk/`,尽量保持原样。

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
5. `port/` 只放编译器适配与 ROM 符号,不得放业务逻辑。

## 3. 构建与验证

```powershell
.\build.bat
# 或
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi-gcc.cmake
cmake --build build
```

Keil 构建(主推路径,亦是后续接 BLE 的路径):

```
keil/phy6222.uvprojx   Target: Boot / App   (MDK5 + ARM Compiler 5)
```

**"测试通过"的定义**(开发期无硬件,以编译级验证为准):

1. 两个目标(`phy6222_boot.elf`、`phy6222_app.elf`)编译链接零错误;
2. `src/`、`boot/`、`shared/`、`port/`(libc/pwrmgr 桩除外)零警告
   (`-Wall -Wextra -Werror`);
3. `build/*.map` 中 SRAM 占用 ≤ 55KB(0x1FFF1838~0x1FFFF400),
   Boot 的 `.boot_loader` ≤ 1KB;
4. `dist/phy6222_app.bin` 头部字段正确、CRC32 与载荷匹配;
5. 若改动了链接脚本,检查 `.hex` 中确实包含 0x1FFF 段。

> Keil 工程无法在当前环境验证(未安装 MDK)。修改 `keil/*.sct` 或
> `keil/phy6222.uvprojx` 时,必须**同步修改** `startup/*.ld` 与
> `shared/flash_map.h`,并至少保证 GCC 构建通过;Keil 侧需在装有
> MDK 的机器上人工确认。

链接器对 ROM 绝对符号的
`Forcing branch to absolute symbol in Thumb mode` 警告属预期,
不计入"零警告"要求。

## 4. 修改纪律

1. 每次修改前:`git status` + 阅读 `CHANGELOG.md` 最新条目;
2. 任何代码/配置/文档改动,先向 `CHANGELOG.md` 追加一条
   (`### yyyy-mm-dd 序号 简述`,写明改动文件与原因);
3. 修改后必须重新构建验证通过才能提交;
4. 提交信息使用 Conventional Commits(`feat:`/`fix:`/`docs:`/
   `build:`/`chore:`/`refactor:`/`test:`),正文写明验证结果;
5. 一次提交只包含一个逻辑变更。

## 5. third_party 纪律(只读)

- `third_party/phy62xx_sdk/components/driver/`:**除已在
  `THIRD_PARTY_NOTICES.md` 登记的 1 行改动外禁止修改**;
- `third_party/cmsis/`:ARM CMSIS 头文件,禁止修改;
- 新增第三方代码必须先登记到 `THIRD_PARTY_NOTICES.md`;
- 需要 GCC 适配时,优先在 `config/`、`port/` 增加兼容层,
  其次才考虑修改原厂源码,并必须登记。

## 6. 编码规范

1. UTF-8(无 BOM)、LF 换行,由 `.gitattributes` 保证;
2. Linux 风格:4 空格缩进,函数左大括号独占一行,
   `if/for/while` 左大括号同行;行宽尽量 ≤ 100 列;
3. 标识符 snake_case;宏全大写;
4. 每个 `.c/.h` 文件头写 `\file` 说明,函数前写
   `\brief/\param/\return`(无参数写 `\param None`);
5. 禁止在中断上下文调用阻塞接口(Boot 的 IAP 除外,它只在前台运行);
6. 不使用动态内存。

## 7. 常见坑(务必牢记)

- **没有 VTOR**:不要写 `SCB->VTOR`,中断由 ROM 跳转表分发;
- **跳转表在 0x1FFF0000**:镜像从 0x1FFF1838 开始,两者不能重叠;
- **Boot 搬运代码必须放在 0x1FFFF400**:APP 映像会覆盖低地址 SRAM;
- **Flash 擦写期间不能执行 Flash 中的代码**:Boot 全部运行在 SRAM;
- **SPIF 缓存**:`clk_init()` + `hal_spif_cache_init()` 之前不要访问
  0x11000000 处的 XIP 代码;
- **镜像头与链接脚本必须同步**:改 `startup/*.ld` 或 `keil/*.sct` 的
  分区常量时,同步改 `shared/flash_map.h`、`shared/image.h`、
  `tools/mkimage.py`;
- **原厂 `my_printf.c`/`pwrmgr.c` 当前不参与编译**,不要误以为可用;
- 串口 IAP 的 CRC 是 CRC32(IEEE),不是原厂 boot sector 的 CRC16。
