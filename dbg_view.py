# -*- coding: utf-8 -*-
"""
解析下位机回传的调试帧（0x10 ~ 0x15），每 100ms 打印一行。

用法：
    python dbg_view.py COM3

帧格式：AA 55 | CMD | int16 小端 | 校验(前5字节累加&0xFF)
"""
import sys
import struct

try:
    import serial
except ImportError:
    print("请先安装 pyserial:  pip install pyserial")
    sys.exit(1)

PORT = sys.argv[1] if len(sys.argv) > 1 else "COM3"
BAUD = 115200

# 每帧只有 2 字节数据，所以用 6 个命令字拼成一组
NAMES = {0x10: "x_px", 0x11: "y_px", 0x12: "v", 0x13: "w", 0x14: "state", 0x15: "rx"}


def main():
    ser = serial.Serial(PORT, BAUD, timeout=1)
    print(f"[dbg_view] 已打开 {PORT} @ {BAUD}")

    buf = bytearray()
    latest = {}
    header_printed = False

    while True:
        chunk = ser.read(128)
        if not chunk:
            continue
        buf.extend(chunk)

        while len(buf) >= 6:
            if buf[0] != 0xAA or buf[1] != 0x55:
                del buf[0]
                continue
            if (sum(buf[:5]) & 0xFF) != buf[5]:
                del buf[0]
                continue

            cmd = buf[2]
            val = struct.unpack('<h', bytes(buf[3:5]))[0]
            del buf[:6]

            if cmd not in NAMES:
                continue

            latest[cmd] = val

            # 收到这一组最后一帧（rx_cnt）就打印整行
            if cmd == 0x15:
                if not header_printed:
                    print("%6s %6s %8s %8s %6s %8s" % ("x_px", "y_px", "v", "w", "state", "rx"))
                    print("-" * 50)
                    header_printed = True

                print("%6d %6d %8.1f %8.1f %6d %8d" % (
                    latest.get(0x10, 0),
                    latest.get(0x11, 0),
                    latest.get(0x12, 0) / 10.0,
                    latest.get(0x13, 0) / 10.0,
                    latest.get(0x14, 0),
                    val & 0xFFFF,
                ))


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\n[dbg_view] 已退出")