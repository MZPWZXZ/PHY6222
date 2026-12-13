#!/usr/bin/env python3
"""PHY6222 串口 IAP 上位机。

与 Boot 的协议见 docs/iap_protocol.md。依赖 pyserial:

    pip install pyserial

用法:
    python tools/iap_host.py -p COM11 dist/phy6222_app.bin
"""

import argparse
import struct
import sys
import time
import zlib

try:
    import serial
except ImportError:
    print("需要 pyserial: pip install pyserial")
    sys.exit(1)

CHUNK = 512


def wait_char(port, expect, timeout=5.0):
    deadline = time.time() + timeout
    while time.time() < deadline:
        c = port.read(1)
        if c:
            if c == expect:
                return True
            print("unexpected: %r" % c)
            return False
    return False


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("image")
    ap.add_argument("-p", "--port", required=True)
    ap.add_argument("-b", "--baud", type=int, default=115200)
    ap.add_argument("--timeout", type=float, default=10.0)
    args = ap.parse_args()

    data = open(args.image, "rb").read()
    crc = zlib.crc32(data[128:]) & 0xFFFFFFFF

    with serial.Serial(args.port, args.baud, timeout=0.2) as port:
        port.reset_input_buffer()
        print("请求升级...")
        port.write(b"U")
        if not wait_char(port, b"R", args.timeout):
            print("Boot 未响应,请复位后 300ms 内重试")
            return 1

        port.write(struct.pack("<II", len(data), crc))
        if not wait_char(port, b"A", args.timeout):
            print("Boot 拒绝参数")
            return 1

        print("发送 %d 字节..." % len(data))
        for off in range(0, len(data), CHUNK):
            port.write(data[off:off + CHUNK])
            if not wait_char(port, b"K", args.timeout):
                print("块 %d 写入失败" % (off // CHUNK))
                return 1
            print("\r%5.1f%%" % (100.0 * (off + CHUNK) / len(data)), end="")

        print()
        if not wait_char(port, b"D", args.timeout):
            print("校验失败")
            return 1
        print("升级完成,Boot 将跳转到 APP")
    return 0


if __name__ == "__main__":
    sys.exit(main())
