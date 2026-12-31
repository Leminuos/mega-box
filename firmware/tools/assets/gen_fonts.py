"""Sinh file .c và fonts.h trong main/ui/fonts từ file TTF."""
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont

FONT_DIR = Path(__file__).resolve().parents[2] / "main" / "ui" / "fonts"
LV_FONT_CONV = "lv_font_conv@1.5.3"

ASCII = "0x20-0x7E"
VIETNAMESE = (
    "0xB0,0xB7,0xC0-0xC3,0xC8-0xCA,0xCC-0xCD,0xD2-0xD5,0xD9-0xDA,0xDD,"
    "0xE0-0xE3,0xE8-0xEA,0xEC-0xED,0xF2-0xF5,0xF9-0xFA,0xFD,"
    "0x102-0x103,0x110-0x111,0x128-0x129,0x168-0x169,0x1A0-0x1A1,0x1AF-0x1B0,"
    "0x1EA0-0x1EF9,0x2026"
)
ARROWS = "0x2191,0x2193"
# Tên bài hát và nghệ sĩ hay dùng: chữ châu Âu, gạch ngang và dấu nháy cong
LATIN = "0xA1-0xFF,0x2013-0x2014,0x2018-0x2019,0x201C-0x201D,0x2022"

# (tên, file TTF, độ đậm, cỡ chữ pixel, ký tự, ghi chú trong fonts.h)
FONTS = [
    ("manrope_12_bold", "Manrope.ttf", 700, 12, f"{ASCII},{VIETNAMESE},{LATIN},{ARROWS}", "Có đủ dấu tiếng Việt và mũi tên lên, xuống"),
    ("manrope_16_extrabold", "Manrope.ttf", 800, 16, f"{ASCII},{VIETNAMESE},{LATIN}", "Có đủ dấu tiếng Việt, dùng cho tiêu đề"),
    ("manrope_26_extrabold", "Manrope.ttf", 800, 26, ASCII, "Chỉ có chữ không dấu"),
    ("manrope_30_extrabold", "Manrope.ttf", 800, 30, "0x2D,0x30-0x39,0xB0", "Chỉ có số, dấu trừ và ký hiệu độ"),
    ("manrope_32_extrabold", "Manrope.ttf", 800, 32, "0x2C-0x2D,0x30-0x39", "Chỉ có số, dấu phẩy và dấu trừ"),
    ("manrope_40_extrabold", "Manrope.ttf", 800, 40, "0x2D,0x30-0x39", "Chỉ có số và dấu trừ"),
    ("manrope_52_extrabold", "Manrope.ttf", 800, 52, "0x2D,0x30-0x3A", "Chỉ có số, dấu trừ và dấu hai chấm"),
]

HEADER = """#pragma once

#include "lvgl.h"

/**
 * @file
 * @brief Font Manrope lấy từ https://github.com/google/fonts/tree/main/ofl/manrope, giấy phép OFL.
 */

{declarations}
"""


def write_if_changed(path, text):
    """Giữ nguyên file không đổi để lần build sau không phải biên dịch lại."""
    if path.exists() and path.read_text(encoding="utf-8") == text:
        return
    path.write_text(text, encoding="utf-8", newline="\n")
    print(f"updated {path.name}")


def run_npx(work_dir, *args):
    npx = shutil.which("npx")
    if npx is None:
        sys.exit("npx not found, install Node.js first")
    result = subprocess.run([npx, "--yes", *args], cwd=work_dir, capture_output=True, text=True, encoding="utf-8")
    if result.returncode != 0:
        sys.exit(f"{args[0]} failed:\n{result.stdout}{result.stderr}")


def generate_font(work_dir, name, ttf, weight, size, ranges):
    font = TTFont(FONT_DIR / ttf)
    if "fvar" in font:   # lv_font_conv không chọn được độ đậm của variable font
        font = instantiateVariableFont(font, {"wght": weight})
    font.save(work_dir / f"{name}.ttf")

    run_npx(work_dir, LV_FONT_CONV, "--font", f"{name}.ttf", "--range", ranges, "--size", str(size),
            "--bpp", "4", "--format", "lvgl", "--no-compress", "--force-fast-kern-format",
            "--lv-include", "lvgl.h", "-o", f"{name}.c")
    source = (work_dir / f"{name}.c").read_text(encoding="utf-8")
    source = source[source.index("#ifdef"):]   # Bỏ khối ghi tham số ở đầu, đã có trong bảng FONTS
    write_if_changed(FONT_DIR / f"{name}.c", source)


def main():
    with tempfile.TemporaryDirectory() as temp:
        for name, ttf, weight, size, ranges, _ in FONTS:
            generate_font(Path(temp), name, ttf, weight, size, ranges)

    macros = [f"LV_FONT_DECLARE({font[0]})" for font in FONTS]
    width = max(map(len, macros))
    declarations = [f"{macro:<{width}}   /**< {font[5]} */" for macro, font in zip(macros, FONTS)]
    write_if_changed(FONT_DIR / "fonts.h", HEADER.format(declarations="\n".join(declarations)))
    print(f"done: {len(FONTS)} fonts")


if __name__ == "__main__":
    main()
