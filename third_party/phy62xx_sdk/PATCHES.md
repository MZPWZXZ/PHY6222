# 原厂 SDK 修改记录

目录 `third_party/phy62xx_sdk/` 来自 PhyPlus **PHY62XX SDK 3.1.1**,
为适配 GCC 构建做了以下**最小改动**。除本文件列出的内容外,
`components/driver/` 下代码与官方版本一致。

## 1. components/driver/flash/flash.c

```diff
-static void hal_cache_tag_flush(void)
+void hal_cache_tag_flush(void)
```

原因:`components/driver/flash/flash.h` 已将该函数声明为非 static,
ARMCC 允许"先非 static 声明、后 static 定义",GCC 直接报错:

```
error: static declaration of 'hal_cache_tag_flush' follows non-static declaration
```

## 2. 未参与编译的原厂文件(源码保留,未修改)

| 文件 | 原因 |
| --- | --- |
| `components/driver/pwrmgr/pwrmgr.c` | `_section_standby_code_` 段混放代码与数据,GCC 报 section type conflict;本工程由 `port/pwrmgr_stub.c` 提供空实现 |
| `components/driver/log/my_printf.c` | 存在 static 冲突与回调原型不一致;`DEBUG_INFO=0` 时不需要 |
| `lib/*.lib` | ARMCC 预编译库,GCC 无法链接 |

启用方式见仓库根目录 `docs/porting.md`。
