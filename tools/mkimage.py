#!/usr/bin/env python3
"""APP 镜像打包工具。

APP 的 ELF 直接链接在运行地址(0x1FFF1838),objcopy 生成的 RAW bin 就是
"SRAM 逐字节映像"。本工具在它前面加 128 字节镜像头,得到可写入
Flash 0x11011000 的完整镜像,并同步生成 Intel HEX。

用法(GCC):
    python tools/mkimage.py --elf build/phy6222_app.elf \
        --objcopy arm-none-eabi-objcopy \
        --out dist/phy6222_app.bin --hex dist/phy6222_app.hex

用法(Keil:输入 fromelf 生成的 raw bin):
    python tools/mkimage.py --raw Objects/phy6222_app_raw.bin \
        --out dist/phy6222_app.bin --hex dist/phy6222_app.hex

镜像头格式见 shared/image.h。
"""

import argparse
import os
import struct
import subprocess
import sys
import time
import zlib

IMG_MAGIC = 0x41323650      # "P62A"
IMG_VERSION = 1
HDR_SIZE = 128
SRAM_RUN = 0x1FFF1838
SRAM_LMA = 0x11011080
FLASH_BASE = 0x11011000
MAX_PAYLOAD = 0x11020000 - SRAM_LMA


def write_ihex(path, data, base):
    """把 data 写成 base 起始的 Intel HEX 文件。"""
    lines = []
    upper = None
    for off in range(0, len(data), 16):
        addr = base + off
        if (addr >> 16) != upper:
            upper = addr >> 16
            rec = bytes([0x02, 0x00, 0x00, 0x04,
                         (upper >> 8) & 0xFF, upper & 0xFF])
            lines.append(":%s%02X" % (rec.hex().upper(), (-sum(rec)) & 0xFF))
        chunk = data[off:off + 16]
        rec = bytes([len(chunk), (addr >> 8) & 0xFF, addr & 0xFF, 0x00]) + chunk
        lines.append(":%s%02X" % (rec.hex().upper(), (-sum(rec)) & 0xFF))
    lines.append(":00000001FF")
    with open(path, "w", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


def main():
    ap = argparse.ArgumentParser()
    src = ap.add_mutually_exclusive_group(required=True)
    src.add_argument("--elf", help="ELF 文件(配合 --objcopy)")
    src.add_argument("--raw", help="已由 fromelf 生成的裸 bin")
    ap.add_argument("--objcopy", help="arm-none-eabi-objcopy 路径")
    ap.add_argument("--nm", help="保留参数(兼容旧调用)")
    ap.add_argument("--out", required=True, help="输出镜像 bin(含镜像头)")
    ap.add_argument("--hex", help="输出 Intel HEX(可选)")
    args = ap.parse_args()

    if args.raw:
        with open(args.raw, "rb") as f:
            payload = f.read()
    else:
        if not args.objcopy:
            raise SystemExit("--elf 模式需要 --objcopy")
        raw_path = args.out + ".raw"
        subprocess.check_call([args.objcopy, "-O", "binary", args.elf, raw_path])
        with open(raw_path, "rb") as f:
            payload = f.read()
        os.remove(raw_path)

    if len(payload) == 0:
        raise SystemExit("empty payload")
    if len(payload) > MAX_PAYLOAD:
        raise SystemExit("payload too large: 0x%X > 0x%X" % (len(payload), MAX_PAYLOAD))

    crc = zlib.crc32(payload) & 0xFFFFFFFF
    image_size = HDR_SIZE + len(payload)

    header = struct.pack(
        "<IHHIIIIII",
        IMG_MAGIC,
        IMG_VERSION,
        HDR_SIZE,
        SRAM_RUN,
        SRAM_LMA,
        len(payload),
        image_size,
        crc,
        int(time.time()) & 0xFFFFFFFF,
    )
    header += b"\x00" * (HDR_SIZE - len(header))
    image = header + payload

    out_dir = os.path.dirname(os.path.abspath(args.out))
    if out_dir:
        os.makedirs(out_dir, exist_ok=True)
    with open(args.out, "wb") as f:
        f.write(image)
    if args.hex:
        hex_dir = os.path.dirname(os.path.abspath(args.hex))
        if hex_dir:
            os.makedirs(hex_dir, exist_ok=True)
        write_ihex(args.hex, image, FLASH_BASE)

    print("image: %s" % args.out)
    print("  sram_run  = 0x%08X" % SRAM_RUN)
    print("  sram_lma  = 0x%08X" % SRAM_LMA)
    print("  sram_size = 0x%08X (%d)" % (len(payload), len(payload)))
    print("  image     = 0x%08X (%d)" % (image_size, image_size))
    print("  crc32     = 0x%08X" % crc)


if __name__ == "__main__":
    sys.exit(main())
