"""Build và nạp firmware qua Type-C, không cần nhấn BOOT và RESET."""
import os
import subprocess
import sys
import time
from pathlib import Path

import serial
from serial.tools import list_ports

FIRMWARE_DIR = Path(__file__).resolve().parent.parent
APP_ID = (0x303A, 0x4001)       # Cổng dữ liệu khi firmware Mega Box đang chạy
DOWNLOAD_ID = (0x303A, 0x1001)  # Cổng nạp của ESP32-S3
DOWNLOAD_BAUD = 1200            # Match với DOWNLOAD_BAUD trong usb_cdc.c
PORT_TIMEOUT_S = 10

MANUAL_HELP = "Hold BOOT, press and release RESET, release BOOT, then run this again."


def find_port(usb_id):
    ports = [p.device for p in list_ports.comports() if (p.vid, p.pid) == usb_id]
    if len(ports) > 1:
        sys.exit(f"More than one board found: {', '.join(ports)}. Unplug the others.")
    return ports[0] if ports else None


def wait_port(usb_id):
    deadline = time.monotonic() + PORT_TIMEOUT_S
    while time.monotonic() < deadline:
        port = find_port(usb_id)
        if port:
            return port
        time.sleep(0.2)
    return None


def request_download_mode(port):
    try:
        serial.Serial(port, DOWNLOAD_BAUD).close()
    except serial.SerialException as err:
        # Box có thể ngắt USB trước khi Windows đóng cổng, khi đó vẫn là thành công.
        if "PermissionError" in str(err):
            sys.exit(f"{port} is in use. Close the app or monitor using it.")


def idf(*args):
    idf_py = Path(os.environ["IDF_PATH"]) / "tools" / "idf.py"
    result = subprocess.run([sys.executable, str(idf_py), *args], cwd=FIRMWARE_DIR)
    if result.returncode != 0:
        sys.exit(result.returncode)


def main():
    if "IDF_PATH" not in os.environ:
        sys.exit("Run this in the ESP-IDF command prompt.")

    # Build trước để lỗi biên dịch không làm box dừng ở chế độ nạp.
    idf("build")

    port = find_port(DOWNLOAD_ID)
    if not port:
        app_port = find_port(APP_ID)
        if not app_port:
            sys.exit(f"Box not found on USB. {MANUAL_HELP}")
        print(f"Switching {app_port} to download mode", flush=True)
        request_download_mode(app_port)
        port = wait_port(DOWNLOAD_ID)
        if not port:
            sys.exit(f"Box did not enter download mode. {MANUAL_HELP}")

    idf("-p", port, "flash")

    if wait_port(APP_ID):
        print("Done, box is running")
    else:
        print("Flashed, but the box has not started. Press RESET.")


if __name__ == "__main__":
    main()
