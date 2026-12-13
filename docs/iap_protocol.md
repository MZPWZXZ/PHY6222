# 串口 IAP 协议

Boot 通过调试串口(UART0,默认 115200 8N1)接收 APP 镜像。
物理引脚见 `src/bsp/board.h`(默认 P09=TX,P10=RX)。

## 1. 进入升级模式

| 场景 | 行为 |
| --- | --- |
| APP 有效 | 上电后 300ms 内等待主机发送 `'U'`(0x55);超时则直接启动 APP |
| APP 无效/空白 | 自动停留并等待升级 |
| 升级失败 | 打印错误后重新等待下一次升级 |

## 2. 帧格式

| 方向 | 内容 | 说明 |
| --- | --- | --- |
| HOST → BOOT | `'U'` (0x55) | 升级请求 |
| BOOT → HOST | `'R'` (0x52) | 就绪 |
| HOST → BOOT | `u32 image_size` | 小端,整个镜像(含 128B 头部)的长度 |
| HOST → BOOT | `u32 crc32` | 小端,载荷(头部之后)的 CRC32 |
| BOOT → HOST | `'A'` (0x41) | 参数合法,开始接收 |
| BOOT → HOST | `'E'` (0x45) | 参数非法 |
| HOST → BOOT | 载荷 | 按 512 字节分块,最后一块可不足 512 |
| BOOT → HOST | `'K'` (0x4B) | 该块写入成功 |
| BOOT → HOST | `'E'` (0x45) | 写入/超时失败 |
| BOOT → HOST | `'D'` (0x44) | 全部写入且 CRC 校验通过 |
| BOOT → HOST | `'E'` (0x45) | 校验失败 |

约束:

- `image_size` 必须是 4 的倍数,范围
  `[128, 0x11020000-0x11011000]`;
- CRC32 使用 IEEE 802.3(反射多项式 0xEDB88320,与 `shared/crc32.c` 和
  Python `zlib.crc32` 一致);
- 每块超时 5s,超时即中止本次升级。

## 3. 时序示例

```
HOST: 55
BOOT: 52
HOST: E4 1C 00 00   (image_size = 0x1CE4)
HOST: 26 A7 A5 FB   (crc32 = 0xFBA5A726)
BOOT: 41
HOST: <512B>  BOOT: 4B
HOST: <512B>  BOOT: 4B
...
HOST: <剩余>  BOOT: 4B
BOOT: 44
(跳转 APP)
```

## 4. 上位机

```powershell
python tools/iap_host.py -p COM11 dist/phy6222_app.bin
```

脚本会读取镜像头所在文件的全部内容,自动计算 CRC32 并分包发送。
