# CHANGELOG

## 2026-12-13

### 2026-12-13 10 用本地实现替代 rf.lib

- 链接 `rf.lib` 会拖入 `patch.o`、`rf_phy_driver.o`,带来
  `g_largeHeap`、`dbg_printf`、`hal_pwrmgr_enter_sleep_rtc_reset` 等
  新的未定义符号(Boot 并不需要 RF/协议栈);
- 改为在 `port/chip_id.c` 中按 `rf.lib` 的 `patch.o` 机器码等价实现
  `chip_id_one_bit_hot_convter()`,两个工程移除 `rf.lib`、加入该文件;
- 更新 `docs/porting.md`、`keil/README.md`、`THIRD_PARTY_NOTICES.md`。

### 2026-12-13 09 修复 Boot 链接缺失符号

- `port/keil/startup_phy6222.s`:`EXPORT __initial_sp`,解决 MicroLIB
  `entry2.o` 的 `L6218E: Undefined symbol __initial_sp`;
- 新增 `port/rom_globals.c`:提供 `g_clk32K_config`、`s_config_swClk1`
  (原厂示例定义在 main.c,本工程不在 main 里重复定义);
- 两个工程加入 `third_party/phy62xx_sdk/lib/rf.lib`,解决 `flash.c` 引用
  的 `chip_id_one_bit_hot_convter` 未定义;
- 更新 `docs/porting.md`、`keil/README.md`、`THIRD_PARTY_NOTICES.md` 的
  库/全局变量说明。

### 2026-12-13 08 拆分为两个独立 Keil 工程

- 现象:Boot 工程里仍出现 `src/main.c` / `app_demo.c`,链接报
  `L6200E: Symbol main multiply defined`;原因是 uVision 保存多 Target
  工程时会把同名源文件组合并到各 Target;
- 处理:拆成 `keil/phy6222_boot.uvprojx`(5 组/16 文件)与
  `keil/phy6222_app.uvprojx`(5 组/15 文件),各自独立输出目录与
  post-build;删除原合并工程 `phy6222.uvprojx`;
- `keil/README.md`、`README.md`、`AGENTS.md`、`docs/architecture.md`
  同步改为"两个工程"的用法;
- 验证:两个工程文件结构校验通过(路径无缺失、无重复文件)。

### 2026-12-13 07 移除 GCC 构建,只保留 Keil

- 删除 GCC/CMake 相关文件:`CMakeLists.txt`、`build.bat`、`cmake/`、
  `startup/*.ld`、`port/phy6222_startup.S`、`port/rom_symbols.ld`、
  `port/libc_shim.c`、`config/phy62xx_{gcc_compat,sdk_prefix,build_config}.h`;
- 原厂 `driver/flash/flash.c` 恢复为官方原样(不再需要 GCC 兼容补丁),
  `THIRD_PARTY_NOTICES.md` 与 `third_party/.../PATCHES.md` 改为"未修改";
- `tools/mkimage.py` 简化为只处理 fromelf 的 `--raw` 输入;
- `README.md`、`AGENTS.md`、`docs/architecture.md`、`docs/porting.md`、
  `keil/README.md`、`.gitignore`、`.gitattributes` 全部改为 Keil-only;
- 验证:仓库仅保留 Keil 工程与源码;编译验证需在 Keil 环境完成。

### 2026-12-13 06 修复 Keil 链接脚本与重复源文件

- `keil/*.sct`:栈区改为合法的「加载域 + 执行域」写法
  (`LR_STACK { ER_STACK ... UNINIT { * (STACK) } }`),修复
  `L6630E/L6629E/L6226E/L6292E` 等解析错误;
- `keil/phy6222.uvprojx`:重建两个 Target 的源码组,去掉重复的
  bsp/shared/driver 组(此前 Boot/App 各 9 组、30 个文件,导致同一文件
  编译两次、对象被改名);现在 Boot 16 个文件、App 15 个文件,无重复;
- Linker Misc 恢复为原厂写法(裸路径作为 symdefs 输入);
  Boot/App 输出目录改为 `Objects\Boot\`、`Objects\App\`;
- `keil/README.md`:补充「更新工程后删除 Objects/Listings/uvoptx」;
- GCC 构建不受影响。

### 2026-12-13 05 Keil 工程健壮性修正

- `keil/phy6222.uvprojx`:Linker Misc 由裸路径改为显式
  `--symdefs=...bb_rom_sym_m0.txt`,避免 ROM 绝对符号未被引入导致
  `clk_init`/`drv_disable_irq` 未定义;两 Target 同步修改;
- `port/keil/startup_phy6222.s`、`keil/*.sct`:注释改为纯 ASCII,
  避免 armasm/armlink 对 UTF-8 注释的兼容性问题;
- `keil/README.md`:补充 AC5 未安装、symdefs 未生效、汇编非 ASCII 等
  常见报错的处理方法;
- GCC 构建不受影响(未改源码/链接脚本),沿用 2026-12-13 04 的验证结果。

### 2026-12-13 04 增加 Keil(MDK)工程

- 新增 `keil/phy6222.uvprojx`(Boot / App 双 Target)、
  `keil/phy6222_boot.sct`、`keil/phy6222_app.sct`、
  `port/keil/startup_phy6222.s` 与 `keil/README.md`;
- 源码改为双编译器通用:内联汇编替换为 CMSIS 内建函数
  (`__NOP`/`__DSB`/`__disable_irq`/`__set_MSP`),Boot 搬运函数段名
  由 `.boot_loader_area` 改为 `boot_loader_area`,`image.h` 的静态断言
  仅在 GCC 下启用;
- `tools/mkimage.py` 增加 `--raw` 输入,供 Keil `fromelf` 产物打包;
- README / AGENTS / docs/porting 增加 Keil 构建说明与 `.sct`↔`.ld`
  对照表;`.gitignore` 增加 Keil 产物;
- 验证:GCC 构建通过(Boot SRAM 10620B、loader 100B,App 7636B,
  app.bin 头部/CRC 校验通过);Keil 工程基于原厂模板生成,
  当前环境无 MDK,**未编译验证**。

### 2026-12-13 03 修复 build.bat

- `build.bat` 改为纯 ASCII + CRLF:之前 UTF-8/LF 的批处理在 cmd 下会被
  错误解析(`'cmake' not recognized`、路径变量错位);同时修正产物文件名
  说明(`.bin`/`.hex`),清理分支改用 label 实现;
- 验证:`build.bat clean` → `build.bat` 全流程通过,产物齐全。

### 2026-12-13 02 构建与镜像头加固

- `CMakeLists.txt`:链接选项增加 `--no-warn-rwx-segments`,消除 Boot
  链接时的 RWX 段告警;
- `shared/image.h`:增加 `_Static_assert(sizeof(hdr) == 128)`,防止头
  结构体与打包工具不一致;
- `README.md`:补充板级默认引脚表;`docs/porting.md`:补充 ROM 跳转表与
  串口 IAP 的中断分发说明;
- 验证:clean build 通过,自研代码零警告;`dist/phy6222_app.bin` 头部
  与 CRC32 校验通过;Boot loader 段 88B。

### 2026-12-13 01 初始工程:PHY6222 Boot + APP 框架

- 从原厂 **PHY62XX SDK 3.1.1** 裁剪出驱动/芯片头/OSAL/BLE 头文件,
  放入 `third_party/phy62xx_sdk/`;驱动源码保持原样,仅
  `components/driver/flash/flash.c` 删除 `hal_cache_tag_flush()` 的
  `static`(GCC 兼容性,已在 THIRD_PARTY_NOTICES 登记)。
- 新增 GCC 适配层 `port/`:
  - `phy6222_startup.S`:复位入口 + 向量表(不写 VTOR);
  - `rom_symbols.ld`:由 `misc/bb_rom_sym_m0.txt` 生成的 ROM 绝对符号;
  - `libc_shim.c`、`pwrmgr_stub.c`。
- 新增 `config/`:ARMCC→GCC 关键字兼容头、芯片/低功耗宏、
  `system_ARMCM0.h` 最小实现。
- 新增分层结构:BSP(`src/bsp/`:clock/uart/led/delay + board.h)、
  应用示例(`src/app/`)、串口 IAP(`boot/`)、共享层
  (`shared/`:flash_map.h、image.h、CRC32)。
- 新增 CMake 构建:`phy6222_boot.elf`、`phy6222_app.elf`,
  `build.bat` 一键构建;`tools/mkimage.py` 生成带头部与 CRC32 的 APP 镜像,
  `tools/iap_host.py` 为上位机。
- 新增文档:README、AGENTS、docs/architecture.md、docs/iap_protocol.md、
  docs/porting.md、THIRD_PARTY_NOTICES.md。
- 验证:两目标编译链接通过;Boot SRAM 10620B(loader 88B),
  APP 7636B;`dist/phy6222_app.bin` 头部与 CRC32 校验通过。
