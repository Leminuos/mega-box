"""Gửi dữ liệu ngẫu nhiên tới box và kiểm tra box trả lại đúng từng byte."""
import os
import sys
import time

import serial

TOTAL_SIZE = 200 * 1024
CHUNK_SIZE = 2048


def main():
    if len(sys.argv) != 2:
        sys.exit("Usage: python tools\\usb_echo_test.py COMx")

    with serial.Serial(sys.argv[1], 115200, timeout=2, write_timeout=2) as port:
        port.reset_input_buffer()
        start = time.perf_counter()
        for offset in range(0, TOTAL_SIZE, CHUNK_SIZE):
            sent = os.urandom(CHUNK_SIZE)
            port.write(sent)
            received = port.read(CHUNK_SIZE)
            if received != sent:
                sys.exit(f"Fail at byte {offset}: sent {len(sent)}, received {len(received)} bytes")
        elapsed = time.perf_counter() - start

    print(f"Pass: {TOTAL_SIZE // 1024} KB echoed correctly, {TOTAL_SIZE / 1024 / elapsed:.0f} KB/s")


if __name__ == "__main__":
    main()
